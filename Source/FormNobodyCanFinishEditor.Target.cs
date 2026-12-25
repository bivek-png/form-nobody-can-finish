using UnrealBuildTool;
public class FormNobodyCanFinishEditorTarget : TargetRules
{
    public FormNobodyCanFinishEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("FormNobodyCanFinish");
    }
}
