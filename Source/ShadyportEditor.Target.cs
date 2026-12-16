using UnrealBuildTool;

public class ShadyportEditorTarget : TargetRules
{
    public ShadyportEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Shadyport");
    }
}
