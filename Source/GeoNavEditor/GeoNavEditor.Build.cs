using UnrealBuildTool;

public class GeoNavEditor : ModuleRules
{
    public GeoNavEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "Slate", "SlateCore",
            "ToolMenus", "GeoNavRuntime"
        });
    }
}