using UnrealBuildTool;

public class RoomDisservice : ModuleRules
{
	public RoomDisservice(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "EnhancedInput", "OnlineSubsystem", "OnlineSubsystemUtils", "AudioCapture", "AudioCaptureCore", "Voice" });
		PublicIncludePaths.Add("RoomDisservice");
	}
}
