using UnrealBuildTool;
using System.Collections.Generic;

public class DoodleJumpDeluxeEditorTarget : TargetRules
{
    public DoodleJumpDeluxeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("DoodleJumpDeluxe");
    }
}