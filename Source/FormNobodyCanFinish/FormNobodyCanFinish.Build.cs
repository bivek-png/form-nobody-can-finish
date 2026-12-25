using UnrealBuildTool;
public class FormNobodyCanFinish : ModuleRules
{
    public FormNobodyCanFinish(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        RuntimeDependencies.Add("$(ProjectDir)/Data/cases.json", StagedFileType.UFS);
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "Json", "JsonUtilities", "UMG", "ApplicationCore" });
    }
}
