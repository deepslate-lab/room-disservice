using UnrealBuildTool;

public class RoomDisservice : ModuleRules
{
	public RoomDisservice(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "OnlineSubsystem", "OnlineSubsystemUtils", "AudioCapture", "AudioCaptureCore" });
		PublicIncludePaths.Add("RoomDisservice");
	}
}
