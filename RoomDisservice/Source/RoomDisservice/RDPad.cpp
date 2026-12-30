#include "RDPad.h"
#include "RoomDisservice.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplicationMessageHandler.h"
#include "HAL/PlatformProcess.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "Misc/App.h"
#include "Misc/ScopeLock.h"
#include <atomic>

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <hidsdi.h>
#include <setupapi.h>
#include <Xinput.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	enum { PadA, PadB, PadX, PadY, PadL1, PadR1, PadL2, PadR2, PadShare, PadOptions, PadL3, PadR3, PadUp, PadDown, PadLeft, PadRight, LeftUp, LeftDown, LeftLeft, LeftRight, PadCount };

	FGamepadKeyNames::Type KeyOf(int32 Button)
	{
		static const FGamepadKeyNames::Type Keys[PadCount] =
		{
			FGamepadKeyNames::FaceButtonBottom, FGamepadKeyNames::FaceButtonRight, FGamepadKeyNames::FaceButtonLeft, FGamepadKeyNames::FaceButtonTop,
			FGamepadKeyNames::LeftShoulder, FGamepadKeyNames::RightShoulder, FGamepadKeyNames::LeftTriggerThreshold, FGamepadKeyNames::RightTriggerThreshold,
			FGamepadKeyNames::SpecialLeft, FGamepadKeyNames::SpecialRight, FGamepadKeyNames::LeftThumb, FGamepadKeyNames::RightThumb,
			FGamepadKeyNames::DPadUp, FGamepadKeyNames::DPadDown, FGamepadKeyNames::DPadLeft, FGamepadKeyNames::DPadRight,
			FGamepadKeyNames::LeftStickUp, FGamepadKeyNames::LeftStickDown, FGamepadKeyNames::LeftStickLeft, FGamepadKeyNames::LeftStickRight
		};
		return Keys[Button];
	}

	FGamepadKeyNames::Type AxisOf(int32 Axis)
	{
		static const FGamepadKeyNames::Type Keys[6] = { FGamepadKeyNames::LeftAnalogX, FGamepadKeyNames::LeftAnalogY, FGamepadKeyNames::RightAnalogX, FGamepadKeyNames::RightAnalogY, FGamepadKeyNames::LeftTriggerAnalog, FGamepadKeyNames::RightTriggerAnalog };
		return Keys[Axis];
	}
}

bool URDPad::Read(const uint8* Bytes, int32 Count, bool bDualSense, FRDPadState& Out)
{
	// Where the sticks, the triggers and the buttons are depends on the model and on cable or Bluetooth.
	int32 Sticks, Triggers, Buttons;
	if (Count >= 10 && Bytes[0] == 0x01 && !(bDualSense && Count >= 64)) { Sticks = 1; Buttons = 5; Triggers = 8; }
	else if (bDualSense && Count >= 64 && Bytes[0] == 0x01) { Sticks = 1; Triggers = 5; Buttons = 8; }
	else if (bDualSense && Count >= 12 && Bytes[0] == 0x31) { Sticks = 2; Triggers = 6; Buttons = 9; }
	else if (!bDualSense && Count >= 12 && Bytes[0] == 0x11) { Sticks = 3; Buttons = 7; Triggers = 10; }
	else { return false; }
	Out = FRDPadState();
	for (int32 i = 0; i < 4; ++i)
	{
		const float Value = FMath::Clamp((Bytes[Sticks + i] - 127.5f) / 127.5f, -1.0f, 1.0f);
		Out.Axes[i] = FMath::Abs(Value) < 0.06f ? 0.0f : i % 2 ? -Value : Value;
	}
	Out.Axes[4] = Bytes[Triggers] / 255.0f;
	Out.Axes[5] = Bytes[Triggers + 1] / 255.0f;
	auto Press = [&Out](int32 Button, bool bDown) { if (bDown) { Out.Buttons |= 1u << Button; } };
	const uint8 Face = Bytes[Buttons];
	const uint8 More = Bytes[Buttons + 1];
	Press(PadX, Face & 0x10);
	Press(PadA, Face & 0x20);
	Press(PadB, Face & 0x40);
	Press(PadY, Face & 0x80);
	// The D-pad is a clock face: 0 is up, then round in eighths. 8 is nothing.
	const int32 Clock = Face & 0x0F;
	Press(PadUp, Clock == 7 || Clock == 0 || Clock == 1);
	Press(PadRight, Clock >= 1 && Clock <= 3);
	Press(PadDown, Clock >= 3 && Clock <= 5);
	Press(PadLeft, Clock >= 5 && Clock <= 7);
	Press(PadL1, More & 0x01);
	Press(PadR1, More & 0x02);
	Press(PadL2, Out.Axes[4] > 0.12f);
	Press(PadR2, Out.Axes[5] > 0.12f);
	Press(PadShare, More & 0x10);
	Press(PadOptions, More & 0x20);
	Press(PadL3, More & 0x40);
	Press(PadR3, More & 0x80);
	Press(LeftUp, Out.Axes[1] > 0.5f);
	Press(LeftDown, Out.Axes[1] < -0.5f);
	Press(LeftLeft, Out.Axes[0] < -0.5f);
	Press(LeftRight, Out.Axes[0] > 0.5f);
	return true;
}

/** Waits for the controller's messages on its own thread, so the game never waits. */
class FRDPadReader : public FRunnable
{
public:
	FRDPadReader() { Thread.Reset(FRunnableThread::Create(this, TEXT("RDPad"), 0, TPri_AboveNormal)); }
	virtual ~FRDPadReader() override
	{
		bStop = true;
		if (Thread) { Thread->Kill(true); }
	}
	virtual void Stop() override { bStop = true; }

	bool Latest(FRDPadState& Out)
	{
		FScopeLock Lock(&Guard);
		Out = State;
		return bFound;
	}

	virtual uint32 Run() override
	{
#if PLATFORM_WINDOWS
		while (!bStop)
		{
			bool bDualSense = false;
			int32 Length = 0;
			HANDLE Pad = Open(bDualSense, Length);
			if (Pad == INVALID_HANDLE_VALUE)
			{
				for (int32 i = 0; i < 20 && !bStop; ++i) { FPlatformProcess::Sleep(0.1f); }
				continue;
			}
			UE_LOG(LogRoom, Display, TEXT("PlayStation controller found (%s)"), bDualSense ? TEXT("DualSense") : TEXT("DualShock 4"));
			TArray<uint8> Bytes;
			Bytes.SetNumZeroed(FMath::Max(Length, 64));
			OVERLAPPED Wait = {};
			Wait.hEvent = CreateEventW(nullptr, 1, 0, nullptr);
			bool bAlive = true;
			while (bAlive && !bStop)
			{
				DWORD Got = 0;
				ResetEvent(Wait.hEvent);
				if (!ReadFile(Pad, Bytes.GetData(), Length, nullptr, &Wait) && GetLastError() != ERROR_IO_PENDING)
				{
					break;
				}
				while (!bStop && WaitForSingleObject(Wait.hEvent, 100) == WAIT_TIMEOUT) {}
				if (bStop)
				{
					CancelIo(Pad);
					GetOverlappedResult(Pad, &Wait, &Got, 1);
					break;
				}
				bAlive = GetOverlappedResult(Pad, &Wait, &Got, 0) != 0;
				FRDPadState Now;
				if (bAlive && URDPad::Read(Bytes.GetData(), static_cast<int32>(Got), bDualSense, Now))
				{
					FScopeLock Lock(&Guard);
					State = Now;
					bFound = true;
				}
			}
			CloseHandle(Wait.hEvent);
			CloseHandle(Pad);
			FScopeLock Lock(&Guard);
			State = FRDPadState();
			bFound = false;
		}
#endif
		return 0;
	}

private:
#if PLATFORM_WINDOWS
	static HANDLE Open(bool& bDualSense, int32& Length)
	{
		HANDLE Found = INVALID_HANDLE_VALUE;
		GUID Hid;
		HidD_GetHidGuid(&Hid);
		HDEVINFO All = SetupDiGetClassDevsW(&Hid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
		if (All == INVALID_HANDLE_VALUE)
		{
			return Found;
		}
		SP_DEVICE_INTERFACE_DATA Each = {};
		Each.cbSize = sizeof(Each);
		for (DWORD i = 0; Found == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(All, nullptr, &Hid, i, &Each); ++i)
		{
			DWORD Size = 0;
			SetupDiGetDeviceInterfaceDetailW(All, &Each, nullptr, 0, &Size, nullptr);
			if (Size < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))
			{
				continue;
			}
			TArray<uint8> Room;
			Room.SetNumZeroed(static_cast<int32>(Size));
			SP_DEVICE_INTERFACE_DETAIL_DATA_W* Detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(Room.GetData());
			Detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
			if (!SetupDiGetDeviceInterfaceDetailW(All, &Each, Detail, Size, nullptr, nullptr))
			{
				continue;
			}
			// First only ask what it is. Nothing is read from keyboards or anything else that is not a Sony controller.
			HANDLE Ask = CreateFileW(Detail->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
			if (Ask == INVALID_HANDLE_VALUE)
			{
				continue;
			}
			HIDD_ATTRIBUTES Who = {};
			Who.Size = sizeof(Who);
			const bool bKnown = HidD_GetAttributes(Ask, &Who) && Who.VendorID == 0x054C;
			const bool bFour = Who.ProductID == 0x05C4 || Who.ProductID == 0x09CC || Who.ProductID == 0x0BA0;
			bDualSense = Who.ProductID == 0x0CE6 || Who.ProductID == 0x0DF2;
			if (bKnown && (bFour || bDualSense))
			{
				PHIDP_PREPARSED_DATA Parsed = nullptr;
				HIDP_CAPS Caps = {};
				if (HidD_GetPreparsedData(Ask, &Parsed))
				{
					HidP_GetCaps(Parsed, &Caps);
					HidD_FreePreparsedData(Parsed);
				}
				// Usage 5 is a game pad. The same controller also shows up as other things.
				if (Caps.UsagePage == 1 && (Caps.Usage == 5 || Caps.Usage == 4) && Caps.InputReportByteLength > 0)
				{
					Length = Caps.InputReportByteLength;
					Found = CreateFileW(Detail->DevicePath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
				}
			}
			CloseHandle(Ask);
		}
		SetupDiDestroyDeviceInfoList(All);
		return Found;
	}
#endif

	TUniquePtr<FRunnableThread> Thread;
	std::atomic<bool> bStop = false;
	FCriticalSection Guard;
	FRDPadState State;
	bool bFound = false;
};

void URDPad::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (!FApp::IsUnattended() && !IsRunningCommandlet())
	{
		Reader = MakeShared<FRDPadReader>();
	}
}

void URDPad::Deinitialize()
{
	Reader.Reset();
	Super::Deinitialize();
}

const URDPad* URDPad::Get(const UObject* Near)
{
	const UWorld* World = Near ? Near->GetWorld() : nullptr;
	const UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<URDPad>() : nullptr;
}

FString URDPad::Seen() const
{
	return bXbox ? TEXT("Controller found: Xbox type") : bSony ? TEXT("Controller found: PlayStation") : TEXT("No controller found. Plug it in, or pair it with Windows first.");
}

void URDPad::Tick(float DeltaTime)
{
	if (!Reader)
	{
		return;
	}
#if PLATFORM_WINDOWS
	const double Now = FPlatformTime::Seconds();
	if (Now > NextLook)
	{
		NextLook = Now + 2.0;
		using FAsk = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
		static const FAsk Ask = []
		{
			HMODULE Library = LoadLibraryW(L"xinput1_4.dll");
			return Library ? reinterpret_cast<FAsk>(reinterpret_cast<void*>(GetProcAddress(Library, "XInputGetState"))) : nullptr;
		}();
		bXbox = false;
		for (DWORD i = 0; Ask && i < 4 && !bXbox; ++i)
		{
			XINPUT_STATE Any = {};
			bXbox = Ask(i, &Any) == ERROR_SUCCESS;
		}
	}
#endif
	FRDPadState Newest;
	bSony = Reader->Latest(Newest);
	// Some programs dress a PlayStation controller up as an Xbox one. Then it would press everything twice.
	Feed(bXbox || !FApp::HasFocus() ? FRDPadState() : Newest);
}

void URDPad::Feed(const FRDPadState& Now)
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}
	FSlateApplication& App = FSlateApplication::Get();
	const FPlatformUserId User = IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser();
	const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
	const double Time = FPlatformTime::Seconds();
	for (int32 i = 0; i < 6; ++i)
	{
		// A stick that is held still has to keep saying so.
		if (Now.Axes[i] != Last.Axes[i] || Now.Axes[i] != 0.0f)
		{
			App.OnControllerAnalog(AxisOf(i), User, Device, Now.Axes[i]);
		}
	}
	for (int32 i = 0; i < PadCount; ++i)
	{
		const bool bDown = (Now.Buttons >> i & 1u) != 0;
		const bool bWas = (Last.Buttons >> i & 1u) != 0;
		if (bDown && !bWas)
		{
			App.OnControllerButtonPressed(KeyOf(i), User, Device, false);
			NextRepeat[i] = Time + 0.35;
		}
		else if (!bDown && bWas)
		{
			App.OnControllerButtonReleased(KeyOf(i), User, Device, false);
		}
		else if (bDown && Time > NextRepeat[i])
		{
			App.OnControllerButtonPressed(KeyOf(i), User, Device, true);
			NextRepeat[i] = Time + 0.12;
		}
	}
	Last = Now;
}
