using UnrealBuildTool;
public class Caldera : ModuleRules {
 public Caldera(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[] { "Core","CoreUObject","Engine","InputCore","ImageWrapper" });
 }
}
