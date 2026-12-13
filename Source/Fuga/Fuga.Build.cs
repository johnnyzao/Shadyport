using UnrealBuildTool;

public class Fuga : ModuleRules
{
    public Fuga(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // The Fuga source files use private helpers with names that repeat across files.
        bUseUnity = false;
        PrivateIncludePaths.AddRange(new[] {
            System.IO.Path.Combine(ModuleDirectory, "Core"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Vehicles"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Equipment"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes/ShootingRange"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes/TestTrack"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes/Simulation"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes/Gallery"),
            System.IO.Path.Combine(ModuleDirectory, "Visuals"),
            System.IO.Path.Combine(ModuleDirectory, "Visuals/Vehicles"),
            System.IO.Path.Combine(ModuleDirectory, "Visuals/Characters"),
            System.IO.Path.Combine(ModuleDirectory, "UI"),
            System.IO.Path.Combine(ModuleDirectory, "Audio"),
            System.IO.Path.Combine(ModuleDirectory, "Tests"),
        });
        PrivateDependencyModuleNames.Add("RenderCore");
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "NetCore", "Niagara",
            "AssetRegistry", "UMG", "Slate", "SlateCore", "MeshDescription", "StaticMeshDescription",
            "AudioMixer"
        });
    }
}
