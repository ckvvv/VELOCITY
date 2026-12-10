using UnrealBuildTool;

public class Velocity : ModuleRules
{
    public Velocity(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "DeveloperSettings"
        });
        PrivateDependencyModuleNames.AddRange(new[] { "EnhancedInput", "InputCore" });
        if (target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("UnrealEd");
        }
    }
}
