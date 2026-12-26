using UnrealBuildTool;

public class Dnd5eEditor : ModuleRules
{
	public Dnd5eEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// File-local helpers have independent names in separate translation units.
		bUseUnity = false;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"Dnd5e",
			"Dnd5eJson",
			"Json",
			"UnrealEd",
			"DeveloperSettings",
			"EditorSubsystem",
			"Settings",
			"ToolMenus",
			"MessageLog",
			"Slate",
			"SlateCore",
			"PropertyEditor",
			"InputCore",
			"EditorStyle",
		});

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.AddRange(new[] { "ole32.lib", "windowscodecs.lib" });
		}
	}
}
