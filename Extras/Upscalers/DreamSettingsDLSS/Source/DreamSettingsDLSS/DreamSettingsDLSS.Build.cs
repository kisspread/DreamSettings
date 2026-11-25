using UnrealBuildTool;

public class DreamSettingsDLSS : ModuleRules
{
    public DreamSettingsDLSS(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DreamSettings", "DLSSBlueprint" });
    }
}
