using UnrealBuildTool;

public class ReleaseSmoke : ModuleRules
{
    public ReleaseSmoke(ReadOnlyTargetRules Target) : base(Target)
    {
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "Projects", "UnrealEd", "BlueprintGraph", "Dnd5e", "Dnd5eJson"
        });
    }
}
