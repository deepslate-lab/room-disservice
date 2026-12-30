#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RDControls.generated.h"

UENUM()
enum class ERDPad : uint8 { Keyboard, Xbox, PlayStation };

enum class ERDButton : uint8 { Move, Jump, Grab, Throw, Use, Scream, Smoke, Menu, Ready, Talk, Radio, Torch };

enum class ERDSetting : uint8 { Resume, Invite, Leave, Pad, MouseSpeed, StickSpeed, InvertLook, Quality, Sound, Music, Mic, MicDevice, ShoutLevel, Voice, FrameLimit, ShowFps, Fullscreen, Quit, Count };

/** What somebody wears. Any of it goes with any uniform colour. */
USTRUCT()
struct FRDLook
{
	GENERATED_BODY()

	UPROPERTY() uint8 Hair = 1;
	UPROPERTY() uint8 HairColour = 0;
	UPROPERTY() uint8 Hat = 0;
	UPROPERTY() uint8 Bottoms = 0;
	UPROPERTY() uint8 Skin = 1;

	/** Hair, hair colour, hat, bottoms, skin. */
	uint8& Slot(int32 Which) { return Which == 0 ? Hair : Which == 1 ? HairColour : Which == 2 ? Hat : Which == 3 ? Bottoms : Skin; }
	static int32 Choices(int32 Which) { static const int32 Many[] = { 6, 6, 11, 3, 5 }; return Many[FMath::Clamp(Which, 0, 4)]; }
	void Tidy() { for (int32 i = 0; i < 5; ++i) { Slot(i) = Slot(i) % Choices(i); } }
	static FRDLook Random() { FRDLook Out; for (int32 i = 0; i < 5; ++i) { Out.Slot(i) = static_cast<uint8>(FMath::RandRange(0, FMath::Min(6, Choices(i)) - 1)); } return Out; }
};

/** The player's own settings, remembered between games. Every input device always works; Pad only changes the button names shown. */
UCLASS(Config = GameUserSettings)
class ROOMDISSERVICE_API URDControls : public UObject
{
	GENERATED_BODY()

public:
	static URDControls& Me() { return *GetMutableDefault<URDControls>(); }
	static ERDPad Get() { return Me().Pad; }
	/** Does not save. */
	static void Set(ERDPad NewPad) { Me().Pad = NewPad; }
	static FString Name(ERDButton Button);

	/** Words for one line of the settings menu. */
	FString Title(ERDSetting Which) const;
	FString Value(ERDSetting Which) const;
	/** Moves a setting one step up or down, applies it and saves. */
	void Change(ERDSetting Which, int32 Direction);
	void ApplyGraphics() const;
	/** Full screen or a window, whichever the player chose. Leaves tests and windows asked for by a start file alone. */
	void ApplyWindow() const;
	/** Tests must not change the player's own settings. */
	static bool IsTest();
	void Remember();
	/** Letters, numbers, spaces and dashes, and not too long. */
	static FString CleanName(const FString& Wanted);
	static FString SillyName();

	UPROPERTY(Config) ERDPad Pad = ERDPad::Keyboard;
	UPROPERTY(Config) float MouseSpeed = 1.0f;
	UPROPERTY(Config) float StickSpeed = 1.0f;
	UPROPERTY(Config) bool bInvertLook = false;
	/** 0 Potato, 1 Low, 2 Medium, 3 High */
	UPROPERTY(Config) int32 Quality = 2;
	/** 0 to 10 */
	UPROPERTY(Config) int32 SoundVolume = 8;
	UPROPERTY(Config) int32 MusicVolume = 5;
	/** Shouting into the microphone screams in the game. */
	UPROPERTY(Config) bool bMic = true;
	/** Empty for whatever Windows uses. */
	UPROPERTY(Config) FString MicName;
	/** 1 whisper to 10 roar */
	UPROPERTY(Config) int32 ShoutLevel = 6;
	/** Voice chat. 0 off, 1 hold a button to talk, 2 always on. Off until somebody asks for it. */
	UPROPERTY(Config) int32 Voice = 0;
	/** Frames per second, 0 for no limit. */
	UPROPERTY(Config) int32 FrameLimit = 60;
	UPROPERTY(Config) bool bShowFps = true;
	UPROPERTY(Config) bool bFullscreen = true;

	// Who we are at work.
	UPROPERTY(Config) FString PlayerName;
	/** The uniform we had last time, or 255. */
	UPROPERTY(Config) uint8 Uniform = 255;
	UPROPERTY(Config) TArray<uint8> Outfit;
	/** The hotel we joined last. */
	UPROPERTY(Config) FString LastAddress;
	/** Shifts finished, which unlock hats and uniforms. Nobody can take these away, not even the bank. */
	UPROPERTY(Config) int32 Shifts = 0;
	/** We were there when the locked room was opened. */
	UPROPERTY(Config) bool bCrown = false;
	FRDLook GetLook();
	void SetLook(FRDLook Look);
};
