using UnrealBuildTool;

public class Shadyport : ModuleRules
{
    public Shadyport(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // The Shadyport source files use private helpers with names that repeat across files.
        bUseUnity = false;
        // UE 5.9 excludes Tests/ from game targets. Non-shipping builds call these probes.
        if (Target.Type == TargetType.Game && Target.Configuration != UnrealTargetConfiguration.Shipping)
            bForceIncludeTestsFolder = true;
        PrivateIncludePaths.AddRange(new[] {
            System.IO.Path.Combine(ModuleDirectory, "Core"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Vehicles"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Equipment"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes/Simulation"),
            System.IO.Path.Combine(ModuleDirectory, "Gameplay/Modes/Gallery"),
            System.IO.Path.Combine(ModuleDirectory, "Visuals"),
            System.IO.Path.Combine(ModuleDirectory, "Visuals/Vehicles"),
            System.IO.Path.Combine(ModuleDirectory, "Visuals/Characters"),
            System.IO.Path.Combine(ModuleDirectory, "UI"),
            System.IO.Path.Combine(ModuleDirectory, "Audio"),
            System.IO.Path.Combine(ModuleDirectory, "Tests"),
            System.IO.Path.Combine(ModuleDirectory, "Online"),
        });
        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "RHI", "GeometryCore", "GeometryFramework", "HTTP", "Json",
            // The first-entry cinematic plays Content/Movies/Booking.mp4 through Electra (UI/ShadyportBooking.cpp).
            "Media", "MediaAssets" });
        if (Target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.Add("Crypt32.lib");
        // Ed25519 check of the guild squad tickets (Online/ShadyportGuildTicket.cpp).
        AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL");
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "NetCore", "Niagara",
            "AssetRegistry", "UMG", "Slate", "SlateCore", "MeshDescription", "StaticMeshDescription",
            "Voice", "AudioMixer", "ApplicationCore", "Sockets"
        });
    }
}
