using UnrealBuildTool;
public class Caldeira : ModuleRules {
 public Caldeira(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[] { "Core","CoreUObject","Engine","InputCore","ImageWrapper" });
 }
}
