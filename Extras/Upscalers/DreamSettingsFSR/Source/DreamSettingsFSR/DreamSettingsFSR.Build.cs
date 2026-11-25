using UnrealBuildTool;

public class DreamSettingsFSR : ModuleRules
{
    public DreamSettingsFSR(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DreamSettings", "FFXFSRTemporalUpscaling", "RHI", "RenderCore", "Renderer" });
        PrivateIncludePaths.Add(System.IO.Path.Combine(EngineDirectory, "Source/Runtime/Renderer/Private"));
    }
}
