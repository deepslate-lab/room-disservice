using UnrealBuildTool;

public class RoomDisservice : ModuleRules
{
	public RoomDisservice(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Each file on its own: several of them use the same short names privately.
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "EnhancedInput", "OnlineSubsystem", "OnlineSubsystemUtils", "AudioCapture", "AudioCaptureCore", "Voice", "Slate", "SlateCore" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// For reading PlayStation controllers.
			PublicSystemLibraries.AddRange(new string[] { "hid.lib", "setupapi.lib" });
		}
		PublicIncludePaths.Add("RoomDisservice");
	}
}
