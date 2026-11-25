using UnrealBuildTool;
public class SettingsHostTarget : TargetRules
{
    public SettingsHostTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("SettingsHost");
    }
}
