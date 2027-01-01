using UnrealBuildTool;

public class HyperionClientEditorTarget : TargetRules
{
	public HyperionClientEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "HyperionDomain", "HyperionNetwork", "HyperionUnreal" });
	}
}
