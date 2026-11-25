using UnrealBuildTool;

public class DreamSettingsXeSS : ModuleRules
{
    public DreamSettingsXeSS(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DreamSettings", "XeSSBlueprint", "XeSSCore", "XeSSSDK" });
    }
}
