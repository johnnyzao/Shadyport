using UnrealBuildTool;

public class CaldeiraEditorTarget : TargetRules
{
    public CaldeiraEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Caldeira");
    }
}

