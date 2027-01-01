using UnrealBuildTool;

public class HyperionClientTarget : TargetRules
{
	public HyperionClientTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "HyperionDomain", "HyperionNetwork", "HyperionUnreal" });
	}
}
