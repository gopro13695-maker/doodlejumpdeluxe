using UnrealBuildTool;
using System.IO;

public class DoodleJumpDeluxe : ModuleRules
{
    public DoodleJumpDeluxe(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // Project headers are organized in folders directly under this module.
        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "AssetRegistry", "ProceduralMeshComponent"
        });
    }
}
