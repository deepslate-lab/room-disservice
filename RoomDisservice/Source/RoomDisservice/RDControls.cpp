#include "RDControls.h"
#include "RDMic.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Scalability.h"
#include "UnrealEngine.h"

FString URDControls::Name(ERDButton Button)
{
	// Move, Jump, Grab, Throw, Use, Scream, Smoke, Menu, Ready
	static const TCHAR* const Names[3][12] =
	{
		{ TEXT("WASD"), TEXT("Space"), TEXT("Left click"), TEXT("Right click"), TEXT("E"), TEXT("Q"), TEXT("F"), TEXT("Esc"), TEXT("R"), TEXT("V"), TEXT("G"), TEXT("T") },
		{ TEXT("Left stick"), TEXT("A"), TEXT("LT"), TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("D-pad down"), TEXT("Menu"), TEXT("D-pad up"), TEXT("D-pad left"), TEXT("D-pad right"), TEXT("RB") },
		{ TEXT("Left stick"), TEXT("Cross"), TEXT("L2"), TEXT("R2"), TEXT("Square"), TEXT("Triangle"), TEXT("D-pad down"), TEXT("Options"), TEXT("D-pad up"), TEXT("D-pad left"), TEXT("D-pad right"), TEXT("R1") },
	};
	return Names[static_cast<int32>(Get())][static_cast<int32>(Button)];
}

FString URDControls::Title(ERDSetting Which) const
{
	switch (Which)
	{
	case ERDSetting::Resume: return TEXT("Back to work");
	case ERDSetting::Invite: return TEXT("Invite friends");
	case ERDSetting::Leave: return TEXT("Quit to main menu");
	case ERDSetting::Pad: return TEXT("Show buttons for");
	case ERDSetting::MouseSpeed: return TEXT("Mouse sensitivity");
	case ERDSetting::StickSpeed: return TEXT("Controller sensitivity");
	case ERDSetting::InvertLook: return TEXT("Invert up and down");
	case ERDSetting::Quality: return TEXT("Graphics quality");
	case ERDSetting::Sound: return TEXT("Sound volume");
	case ERDSetting::Music: return TEXT("Music volume");
	case ERDSetting::Mic: return TEXT("Shout to scream");
	case ERDSetting::MicDevice: return TEXT("Microphone");
	case ERDSetting::ShoutLevel: return TEXT("How loud is a scream");
	case ERDSetting::Voice: return TEXT("Voice chat");
	case ERDSetting::FrameLimit: return TEXT("FPS limit");
	case ERDSetting::ShowFps: return TEXT("Show FPS");
	case ERDSetting::Fullscreen: return TEXT("Full screen");
	case ERDSetting::Quit: return TEXT("Quit to Windows");
	default: return FString();
	}
}

FString URDControls::Value(ERDSetting Which) const
{
	auto OnOff = [](bool bOn) { return FString(bOn ? TEXT("On") : TEXT("Off")); };
	switch (Which)
	{
	case ERDSetting::Pad: return Pad == ERDPad::Keyboard ? TEXT("Keyboard and mouse") : Pad == ERDPad::Xbox ? TEXT("Xbox") : TEXT("PlayStation");
	case ERDSetting::MouseSpeed: return FString::Printf(TEXT("%.1f"), MouseSpeed);
	case ERDSetting::StickSpeed: return FString::Printf(TEXT("%.1f"), StickSpeed);
	case ERDSetting::InvertLook: return OnOff(bInvertLook);
	case ERDSetting::Quality:
	{
		static const TCHAR* const Levels[] = { TEXT("Potato"), TEXT("Low"), TEXT("Medium"), TEXT("High") };
		return Levels[FMath::Clamp(Quality, 0, 3)];
	}
	case ERDSetting::Sound: return FString::FromInt(SoundVolume);
	case ERDSetting::Music: return FString::FromInt(MusicVolume);
	case ERDSetting::Mic: return OnOff(bMic);
	case ERDSetting::MicDevice: return MicName.IsEmpty() ? FString(TEXT("Windows default")) : MicName.Len() > 26 ? MicName.Left(24) + TEXT("..") : MicName;
	case ERDSetting::ShoutLevel: return FString::FromInt(ShoutLevel);
	case ERDSetting::Voice: return Voice == 0 ? FString(TEXT("Off")) : Voice == 1 ? FString::Printf(TEXT("Hold %s to talk"), *Name(ERDButton::Talk)) : FString(TEXT("Always on"));
	case ERDSetting::FrameLimit: return FrameLimit > 0 ? FString::FromInt(FrameLimit) : FString(TEXT("None"));
	case ERDSetting::ShowFps: return OnOff(bShowFps);
	case ERDSetting::Fullscreen: return OnOff(bFullscreen);
	default: return FString();
	}
}

void URDControls::Change(ERDSetting Which, int32 Direction)
{
	auto Slide = [Direction](float Now) { return FMath::Clamp(FMath::RoundToFloat((Now + 0.1f * Direction) * 10.0f) / 10.0f, 0.1f, 4.0f); };
	switch (Which)
	{
	case ERDSetting::Pad: Pad = static_cast<ERDPad>((static_cast<int32>(Pad) + Direction + 3) % 3); break;
	case ERDSetting::MouseSpeed: MouseSpeed = Slide(MouseSpeed); break;
	case ERDSetting::StickSpeed: StickSpeed = Slide(StickSpeed); break;
	case ERDSetting::InvertLook: bInvertLook = !bInvertLook; break;
	case ERDSetting::Quality: Quality = (Quality + Direction + 4) % 4; ApplyGraphics(); break;
	case ERDSetting::Sound: SoundVolume = FMath::Clamp(SoundVolume + Direction, 0, 10); break;
	case ERDSetting::Music: MusicVolume = FMath::Clamp(MusicVolume + Direction, 0, 10); break;
	case ERDSetting::Mic: bMic = !bMic; break;
	case ERDSetting::MicDevice:
	{
		TArray<FString> Names = { FString() };
		if (const URDMic* Mic = URDMic::Get(GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr))
		{
			Names.Append(Mic->Names());
		}
		MicName = Names[(FMath::Max(0, Names.Find(MicName)) + Direction + Names.Num()) % Names.Num()];
		break;
	}
	case ERDSetting::ShoutLevel: ShoutLevel = FMath::Clamp(ShoutLevel + Direction, 1, 10); break;
	case ERDSetting::Voice: Voice = (Voice + Direction + 3) % 3; break;
	case ERDSetting::FrameLimit:
	{
		const TArray<int32> Limits = { 30, 45, 60, 90, 120, 0 };
		FrameLimit = Limits[(FMath::Max(0, Limits.Find(FrameLimit)) + Direction + Limits.Num()) % Limits.Num()];
		ApplyGraphics();
		break;
	}
	case ERDSetting::ShowFps: bShowFps = !bShowFps; break;
	case ERDSetting::Fullscreen:
		bFullscreen = !bFullscreen;
		ApplyWindow();
		break;
	default: return;
	}
	Remember();
}

bool URDControls::IsTest()
{
	const TCHAR* Line = FCommandLine::Get();
	return FParse::Param(Line, TEXT("RoomSelfTest")) || FParse::Param(Line, TEXT("RoomTitleTest")) || FParse::Param(Line, TEXT("RoomBot"));
}

void URDControls::Remember()
{
	if (!IsTest())
	{
		SaveConfig();
	}
}

void URDControls::ApplyWindow() const
{
	UGameUserSettings* Window = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Window || GIsEditor || IsTest() || FParse::Param(FCommandLine::Get(), TEXT("nullrhi")))
	{
		return;
	}
	const EWindowMode::Type Wanted = bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
	if (GSystemResolution.WindowMode != Wanted)
	{
		Window->SetFullscreenMode(Wanted);
		Window->SetScreenResolution(bFullscreen ? Window->GetDesktopResolution() : FIntPoint(1280, 720));
		Window->ApplyResolutionSettings(false);
		Window->SaveSettings();
	}
}

FString URDControls::CleanName(const FString& Wanted)
{
	FString Out;
	for (const TCHAR Letter : Wanted)
	{
		if ((FChar::IsAlnum(Letter) || Letter == TEXT(' ') || Letter == TEXT('-')) && Out.Len() < 14)
		{
			Out.AppendChar(Letter);
		}
	}
	return Out.TrimStartAndEnd();
}

FString URDControls::SillyName()
{
	static const TCHAR* const First[] = { TEXT("Damp"), TEXT("Sir"), TEXT("Soggy"), TEXT("Tiny"), TEXT("Nervous"), TEXT("Big"), TEXT("Uncle"), TEXT("Greasy"), TEXT("Lady"), TEXT("Sleepy") };
	static const TCHAR* const Second[] = { TEXT("Towel"), TEXT("Mop"), TEXT("Pillow"), TEXT("Trolley"), TEXT("Bucket"), TEXT("Doorbell"), TEXT("Slipper"), TEXT("Soap"), TEXT("Lamp"), TEXT("Biscuit") };
	return CleanName(FString(First[FMath::RandRange(0, UE_ARRAY_COUNT(First) - 1)]) + TEXT(" ") + Second[FMath::RandRange(0, UE_ARRAY_COUNT(Second) - 1)]);
}

FRDLook URDControls::GetLook()
{
	FRDLook Look = FRDLook::Random();
	if (Outfit.Num() == 5)
	{
		for (int32 i = 0; i < 5; ++i)
		{
			Look.Slot(i) = Outfit[i];
		}
		Look.Tidy();
	}
	else
	{
		SetLook(Look);
	}
	return Look;
}

void URDControls::SetLook(FRDLook Look)
{
	Outfit.SetNum(5);
	for (int32 i = 0; i < 5; ++i)
	{
		Outfit[i] = Look.Slot(i);
	}
	Remember();
}

void URDControls::ApplyGraphics() const
{
	static const int32 Levels[] = { 0, 0, 1, 2 };
	static const float Sharpness[] = { 55.0f, 80.0f, 100.0f, 100.0f };
	const int32 Index = FMath::Clamp(Quality, 0, 3);
	Scalability::FQualityLevels Wanted;
	Wanted.SetFromSingleQualityLevel(Levels[Index]);
	Wanted.ResolutionQuality = Sharpness[Index];
	Scalability::SetQualityLevels(Wanted, true);
	if (IConsoleVariable* Limit = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		Limit->Set(static_cast<float>(FrameLimit), ECVF_SetByConsole);
	}
}
