using UnrealBuildTool;

public class RoomDisserviceEditorTarget : TargetRules
{
	public RoomDisserviceEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("RoomDisservice");
	}
}
