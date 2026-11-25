using UnrealBuildTool;
public class SettingsHost : ModuleRules
{
    public SettingsHost(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "DreamSettings", "DreamSettingsUI", "DreamGUI", "DreamGUIInput",
            "DreamGUIControls", "Slate", "SlateCore", "RenderCore", "RHI", "Json", "EnhancedInput", "InputCore" });
    }
}
