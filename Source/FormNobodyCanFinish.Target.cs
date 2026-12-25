using UnrealBuildTool;
public class FormNobodyCanFinishTarget : TargetRules
{
    public FormNobodyCanFinishTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("FormNobodyCanFinish");
    }
}
