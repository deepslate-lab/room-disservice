#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RDControls.generated.h"

UENUM()
enum class ERDPad : uint8 { Keyboard, Xbox, PlayStation };

enum class ERDButton : uint8 { Move, Jump, Grab, Throw, Use, Scream, Smoke, Menu };

enum class ERDSetting : uint8 { Resume, Invite, Pad, MouseSpeed, StickSpeed, InvertLook, Quality, Sound, Music, Mic, MicDevice, ShoutLevel, FrameLimit, ShowFps, Fullscreen, Quit, Count };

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
	/** Frames per second, 0 for no limit. */
	UPROPERTY(Config) int32 FrameLimit = 60;
	UPROPERTY(Config) bool bShowFps = true;
};
