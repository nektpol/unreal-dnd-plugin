// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Settings/Dnd5eEditorDatasetSettings.h"
#include "Settings/Dnd5eEditorItemDatasetSettings.h"
#include "Settings/Dnd5eEditorLibrarySettings.h"
#include "Settings/Classes/Dnd5eEditorClassDatasetSettings.h"
#include "Settings/Origins/Dnd5eEditorOriginDatasetSettings.h"
#include "Settings/Volume/Dnd5eEditorVolumeDatasetSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eEditorLibrarySettingsTest, "Dnd5e.Editor.Library.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eEditorLibrarySettingsTest::RunTest(const FString& Parameters)
{
	auto* Profile = NewObject<UDnd5eEditorLibrarySettings>();
	Profile->DatasetRoot.Path = TEXT("relative-library");
	const FString PreviousRoot = GetDefault<UDnd5eEditorDatasetSettings>()->DatasetRoot.Path;
	FText Error;
	TestFalse(TEXT("Reject a relative library before changing settings"), Profile->ApplyToBrowsers(Error));
	TestFalse(TEXT("Report the invalid profile"), Error.IsEmpty());
	TestEqual(TEXT("An invalid profile preserves the saved selection"), GetDefault<UDnd5eEditorDatasetSettings>()->DatasetRoot.Path, PreviousRoot);

	auto* Spells = NewObject<UDnd5eEditorDatasetSettings>();
	Spells->DatasetRoot.Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
	Spells->SpellFluffFiles.SetNum(1);
	Spells->SpellFluffFiles[0].FilePath = Spells->DatasetRoot.Path / TEXT("spells/fluff-spells-test.json");
	Spells->EditionPolicyId = TEXT("test-edition");
	Spells->bValidateContent = true;
	const auto SpellRequest = Spells->MakeLoadRequest();
	TestTrue(TEXT("Supplement paths are relative to the data root"), SpellRequest.SpellFluffFiles == TArray<FString>{TEXT("spells/fluff-spells-test.json")});
	TestEqual(TEXT("Edition policy is forwarded"), SpellRequest.EditionPolicyId, Spells->EditionPolicyId);
	TestTrue(TEXT("Content validation is forwarded"), SpellRequest.bValidateContent);

	auto* Items = NewObject<UDnd5eEditorItemDatasetSettings>();
	Items->DatasetRoot.Path = Spells->DatasetRoot.Path;
	Items->VariantFiles.SetNum(1);
	Items->VariantFiles[0].FilePath = Items->DatasetRoot.Path / TEXT("magicvariants.json");
	Items->VariantSelections.AddDefaulted_GetRef().VariantIndex = 3;
	const auto ItemRequest = Items->MakeLoadRequest();
	TestTrue(TEXT("Variant files and explicit selections are forwarded"), ItemRequest.VariantFiles == TArray<FString>{TEXT("magicvariants.json")} &&
		ItemRequest.VariantSelections.Num() == 1 && ItemRequest.VariantSelections[0].VariantIndex == 3);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eEditorLibrarySnapshotTest, "Dnd5e.Editor.Library.LocalSnapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eEditorLibrarySnapshotTest::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eLibraryRoot="), Root)) { return true; }

	auto* Profile = NewObject<UDnd5eEditorLibrarySettings>();
	Profile->DatasetRoot.Path = Root;
	Profile->ArtworkRoot.Path.Reset();
	Profile->bIncludeSupplementary = true;
	TArray<FFilePath> Primary, Fluff;
	FText Error;
	const bool bResolved = Profile->ResolveFiles(Primary, Fluff, Error);
	if (!TestTrue(Error.IsEmpty() ? TEXT("Full library inputs resolve") : *Error.ToString(), bResolved)) { return false; }
	TestEqual(TEXT("All primary spell files are selected"), Primary.Num(), 18);
	TestEqual(TEXT("All indexed spell supplements are selected"), Fluff.Num(), 10);
	// This switch is for disposable editor projects because it exercises the real settings save.
	if (FParse::Param(FCommandLine::Get(), TEXT("Dnd5eLibraryVerifyApply")))
	{
		if (!TestTrue(TEXT("Apply the full library to all saved browser settings"), Profile->ApplyToBrowsers(Error))) { return false; }
		const auto* Classes = GetDefault<UDnd5eEditorClassDatasetSettings>();
		const auto* Origins = GetDefault<UDnd5eEditorOriginDatasetSettings>();
		const auto* Volumes = GetDefault<UDnd5eEditorVolumeDatasetSettings>();
		TestTrue(TEXT("Classes use the class index root with character options from the library"),
			FPaths::IsSamePath(Classes->DatasetRoot.Path, Root / TEXT("class")) && Classes->bLoadCharacterOptions &&
			FPaths::IsSamePath(Classes->OptionDatasetRoot.Path, Root));
		TestTrue(TEXT("Species and volumes use the library root and common namespace"),
			FPaths::IsSamePath(Origins->DatasetRoot.Path, Root) && FPaths::IsSamePath(Volumes->DatasetRoot.Path, Root) &&
			Classes->DatasetNamespace == Profile->DatasetNamespace && Origins->DatasetNamespace == Profile->DatasetNamespace &&
			Volumes->DatasetNamespace == Profile->DatasetNamespace);
		TestTrue(TEXT("Saved spell selections include the indexed supplements"),
			GetDefault<UDnd5eEditorDatasetSettings>()->SpellFluffFiles.Num() == Fluff.Num());
	}
	Profile->bIncludeSupplementary = false;
	TestTrue(TEXT("Primary-only selection still works"), Profile->ResolveFiles(Primary, Fluff, Error) && Fluff.IsEmpty());

	auto* Session = NewObject<UDnd5eEditorVariantRuleDatasetSubsystem>();
	const FString Namespace = TEXT("editor-library-snapshot");
	const auto& Result = Session->LoadSelection(Root, Namespace, true, true, true);
	if (!TestTrue(TEXT("Rules browser loads variant and shared rules together"), Result.Status == EDnd5eJsonReadStatus::Success)) { return false; }
	const auto* Catalog = Session->GetCatalog();
	TestTrue(TEXT("Variant rules remain in the catalog"), !Catalog->QueryIds(Namespace, Dnd5e::Category::Rule, {}, {}).IsEmpty());
	TestTrue(TEXT("Shared conditions are available"), !Catalog->QueryIds(Namespace, Dnd5e::Category::Condition, {}, {}).IsEmpty());
	TestTrue(TEXT("Shared languages are available"), !Catalog->QueryIds(Namespace, Dnd5e::Category::Language, {}, {}).IsEmpty());
	return !HasAnyErrors();
}

#endif
