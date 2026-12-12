using UnrealBuildTool;

public class Fuga : ModuleRules
{
    public Fuga(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.Add("RenderCore");
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "NetCore", "Niagara",
            "AssetRegistry", "UMG", "Slate", "SlateCore", "MeshDescription", "StaticMeshDescription"
        });
    }
}
