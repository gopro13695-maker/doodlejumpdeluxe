using UnrealBuildTool;
using System.IO;

public class DoodleJumpDeluxe : ModuleRules
{
    public DoodleJumpDeluxe(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // Project headers are organized in folders directly under this module
        // (Characters/, Game/, Platforms/, Pickups/, UI/, WorldGeneration/).
        // Add the module root so includes such as "Characters/DoodleCharacter.h"
        // resolve consistently in every translation unit.
        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore"
        });
    }
}