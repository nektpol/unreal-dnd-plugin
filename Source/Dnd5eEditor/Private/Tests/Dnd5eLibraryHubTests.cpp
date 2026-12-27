// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Browser/Library/SDnd5eLibraryHub.h"
#include "Framework/Docking/TabManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Settings/Dnd5eEditorLibrarySettings.h"
#include "ToolMenu.h"
#include "ToolMenuSection.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLibraryHubBatchTest, "Dnd5e.Editor.LibraryHub.Batch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eLibraryHubBatchTest::RunTest(const FString& Parameters)
{
	TArray<FName> Visited;
	TArray<FDnd5eLibraryEntry> Entries;
	for (FName Id : { FName(TEXT("First")), FName(TEXT("Failed")), FName(TEXT("Last")) })
	{
		auto& Entry = Entries.AddDefaulted_GetRef();
		Entry.BrowserId = Id;
		Entry.GroupId = TEXT("Characters");
		Entry.Label = FText::FromName(Id);
		Entry.Load = [Id, &Visited](FMessageLog* Log)
		{
			Visited.Add(Id);
			return Log != nullptr && Id != TEXT("Failed");
		};
	}
	const auto Hub = SNew(SDnd5eLibraryHub).Entries(Entries);
	const auto Result = Hub->LoadAll(false);
	TestTrue(TEXT("A failed catalog does not stop the next catalog"),
		Visited == TArray<FName>{ TEXT("First"), TEXT("Failed"), TEXT("Last") });
	TestEqual(TEXT("Successful catalogs are counted"), Result.Loaded, 2);
	TestEqual(TEXT("Failed catalogs are counted"), Result.Failed, 1);
	TestEqual(TEXT("Nothing was skipped"), Result.Skipped, 0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLibraryHubMenuTest, "Dnd5e.Editor.LibraryHub.Menu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eLibraryHubMenuTest::RunTest(const FString& Parameters)
{
	auto* Menus = UToolMenus::Get();
	auto* Top = Menus->FindMenu(TEXT("LevelEditor.MainMenu.Tools"));
	const auto* Dnd5e = Top ? Top->FindSection(TEXT("Dnd5e")) : nullptr;
	if (!Dnd5e && !FApp::CanEverRender()) { return true; }
	if (!TestTrue(TEXT("Tools contains one Dnd5e submenu"), Dnd5e && Dnd5e->Blocks.Num() == 1 && Dnd5e->FindEntry(TEXT("Dnd5e"))))
	{
		return false;
	}
	TestTrue(TEXT("The hub tab can be opened"), FGlobalTabmanager::Get()->HasTabSpawner(Dnd5eLibraryHubTabName));
	auto* Library = Menus->FindMenu(TEXT("LevelEditor.MainMenu.Tools.Dnd5e"));
	const auto* Commands = Library ? Library->FindSection(TEXT("Library")) : nullptr;
	TestTrue(TEXT("The main submenu offers the hub and one load action"),
		Commands && Commands->FindEntry(TEXT("Dnd5eLibraryHub")) && Commands->FindEntry(TEXT("Dnd5eLoadAll")));
	int32 BrowserCount = 0;
	for (const auto& Group : GetDnd5eLibraryGroups())
	{
		const FString GroupPath = TEXT("LevelEditor.MainMenu.Tools.Dnd5e.") + Group.Id.ToString();
		auto* Menu = Menus->FindMenu(FName(*GroupPath));
		const auto* Datasets = Menu ? Menu->FindSection(TEXT("Datasets")) : nullptr;
		if (!TestNotNull(TEXT("Each configured group has a dataset submenu"), Datasets)) { continue; }
		for (const auto& Entry : Datasets->Blocks)
		{
			++BrowserCount;
			TestTrue(TEXT("Each menu opens a registered browser"), FGlobalTabmanager::Get()->HasTabSpawner(Entry.Name));
			auto* Dataset = Menus->FindMenu(FName(*(GroupPath + TEXT(".") + Entry.Name.ToString())));
			const auto* Actions = Dataset ? Dataset->FindSection(TEXT("Actions")) : nullptr;
			TestTrue(TEXT("Every dataset retains open, load and settings actions"),
				Actions && Actions->FindEntry(TEXT("Open")) && Actions->FindEntry(TEXT("Load")) && Actions->FindEntry(TEXT("Settings")));
		}
	}
	TestEqual(TEXT("Every browser appears in the hierarchy"), BrowserCount, 22);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLibraryHubSnapshotTest, "Dnd5e.Editor.LibraryHub.LocalSnapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eLibraryHubSnapshotTest::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eHubSnapshotRoot="), Root)) { return true; }

	// The opt-in snapshot exercises the real settings save and session loads in a disposable host.
	auto* Profile = GetMutableDefault<UDnd5eEditorLibrarySettings>();
	Profile->DatasetRoot.Path = Root;
	Profile->ArtworkRoot.Path.Reset();
	Profile->bIncludeSupplementary = true;
	FText Error;
	if (!TestTrue(TEXT("Configure the local snapshot"), Profile->ApplyToBrowsers(Error)))
	{
		AddError(Error.ToString());
		return false;
	}
	const auto Tab = FGlobalTabmanager::Get()->TryInvokeTab(Dnd5eLibraryHubTabName);
	if (!TestTrue(TEXT("Open the production library hub"), Tab.IsValid())) { return false; }
	const auto Hub = StaticCastSharedRef<SDnd5eLibraryHub>(Tab->GetContent());
	const auto Result = Hub->LoadAll(false);
	TestEqual(TEXT("All configured snapshot catalogs loaded"), Result.Loaded, 22);
	TestEqual(TEXT("No catalog failed"), Result.Failed, 0);
	TestEqual(TEXT("No catalog was skipped"), Result.Skipped, 0);
	Tab->RequestCloseTab();
	return !HasAnyErrors();
}

#endif
