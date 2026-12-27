// Developed by Neko Creative Technologies
#include "Dnd5eEditor.h"

#include "Browser/Library/SDnd5eLibraryHub.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/Docking/TabManager.h"
#include "ISettingsModule.h"
#include "Logging/MessageLog.h"
#include "Settings/Dnd5eEditorLibrarySettings.h"
#include "Textures/SlateIcon.h"
#include "ToolMenu.h"
#include "ToolMenuSection.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "Dnd5eEditorLibrary"

namespace
{
	void OpenLibrarySettings()
	{
		const auto* Settings = GetDefault<UDnd5eEditorLibrarySettings>();
		FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer(
			Settings->GetContainerName(), Settings->GetCategoryName(), Settings->GetSectionName());
	}

	void ApplyLibrarySettings()
	{
		FMessageLog Log(TEXT("Dnd5eDataset"));
		Log.SuppressLoggingToOutputLog();
		Log.NewPage(LOCTEXT("ApplyPage", "Dnd5e library settings"));
		FText Error;
		if (GetMutableDefault<UDnd5eEditorLibrarySettings>()->ApplyToBrowsers(Error))
		{
			Log.Info(LOCTEXT("Applied", "Saved dataset selections for all Dnd5e browsers. Use Load All to refresh the library."));
		}
		else
		{
			Log.Error(Error);
		}
		Log.Open(EMessageSeverity::Info, true);
	}
}

TArray<FDnd5eLibraryEntry> FDnd5eEditorModule::MakeLibraryEntries()
{
	using Module = FDnd5eEditorModule;
	const auto Entry = [this](FName Browser, FName Group, const FText& Label,
		void (Module::*Open)(), void (Module::*Settings)(), bool (Module::*Load)(FMessageLog*))
	{
		return FDnd5eLibraryEntry{ Browser, Group, Label, FSimpleDelegate::CreateRaw(this, Open),
			FSimpleDelegate::CreateRaw(this, Settings), [this, Load](FMessageLog* Log) { return (this->*Load)(Log); } };
	};
	return {
		Entry(TEXT("Dnd5eSpellBrowser"), TEXT("Characters"), LOCTEXT("Spell", "Spells"), &Module::OpenSpellBrowser, &Module::OpenDatasetSettings, &Module::LoadDataset),
		Entry(TEXT("Dnd5eClassBrowser"), TEXT("Characters"), LOCTEXT("Class", "Classes"), &Module::OpenClassBrowser, &Module::OpenClassDatasetSettings, &Module::LoadClassDataset),
		Entry(TEXT("Dnd5eOriginBrowser"), TEXT("Characters"), LOCTEXT("Origin", "Species and Backgrounds"), &Module::OpenOriginBrowser, &Module::OpenOriginDatasetSettings, &Module::LoadOriginDataset),
		Entry(TEXT("Dnd5ePsionicBrowser"), TEXT("Characters"), LOCTEXT("Psionic", "Psionics"), &Module::OpenPsionicBrowser, &Module::OpenPsionicDatasetSettings, &Module::LoadPsionicDataset),
		Entry(TEXT("Dnd5eRewardBrowser"), TEXT("Characters"), LOCTEXT("Reward", "Rewards"), &Module::OpenRewardBrowser, &Module::OpenRewardDatasetSettings, &Module::LoadRewardDataset),
		Entry(TEXT("Dnd5eFacilityBrowser"), TEXT("Characters"), LOCTEXT("Facility", "Bastions"), &Module::OpenFacilityBrowser, &Module::OpenFacilityDatasetSettings, &Module::LoadFacilityDataset),
		Entry(TEXT("Dnd5eItemBrowser"), TEXT("Equipment"), LOCTEXT("Item", "Items"), &Module::OpenItemBrowser, &Module::OpenItemDatasetSettings, &Module::LoadItemDataset),
		Entry(TEXT("Dnd5eObjectBrowser"), TEXT("Equipment"), LOCTEXT("Object", "Objects"), &Module::OpenObjectBrowser, &Module::OpenObjectDatasetSettings, &Module::LoadObjectDataset),
		Entry(TEXT("Dnd5eVehicleBrowser"), TEXT("Equipment"), LOCTEXT("Vehicle", "Vehicles"), &Module::OpenVehicleBrowser, &Module::OpenVehicleDatasetSettings, &Module::LoadVehicleDataset),
		Entry(TEXT("Dnd5eBestiaryBrowser"), TEXT("Encounters"), LOCTEXT("Bestiary", "Bestiary"), &Module::OpenBestiaryBrowser, &Module::OpenBestiaryDatasetSettings, &Module::LoadBestiaryDataset),
		Entry(TEXT("Dnd5eTrapHazardBrowser"), TEXT("Encounters"), LOCTEXT("TrapHazard", "Traps and Hazards"), &Module::OpenTrapHazardBrowser, &Module::OpenTrapHazardDatasetSettings, &Module::LoadTrapHazardDataset),
		Entry(TEXT("Dnd5eEncounterBrowser"), TEXT("Encounters"), LOCTEXT("Encounter", "Random Encounters"), &Module::OpenEncounterBrowser, &Module::OpenEncounterDatasetSettings, &Module::LoadEncounterDataset),
		Entry(TEXT("Dnd5eCultBoonBrowser"), TEXT("Encounters"), LOCTEXT("CultBoon", "Cults and Boons"), &Module::OpenCultBoonBrowser, &Module::OpenCultBoonDatasetSettings, &Module::LoadCultBoonDataset),
		Entry(TEXT("Dnd5eVariantRuleBrowser"), TEXT("Reference"), LOCTEXT("VariantRule", "Variant and Shared Rules"), &Module::OpenVariantRuleBrowser, &Module::OpenVariantRuleDatasetSettings, &Module::LoadVariantRuleDataset),
		Entry(TEXT("Dnd5eVolumeBrowser"), TEXT("Reference"), LOCTEXT("Volume", "Books and Adventures"), &Module::OpenVolumeBrowser, &Module::OpenVolumeDatasetSettings, &Module::LoadVolumeDataset),
		Entry(TEXT("Dnd5eDeityBrowser"), TEXT("Reference"), LOCTEXT("Deity", "Deities"), &Module::OpenDeityBrowser, &Module::OpenDeityDatasetSettings, &Module::LoadDeityDataset),
		Entry(TEXT("Dnd5eLifeBrowser"), TEXT("Reference"), LOCTEXT("Life", "Names and Life History"), &Module::OpenLifeBrowser, &Module::OpenLifeDatasetSettings, &Module::LoadLifeDataset),
		Entry(TEXT("Dnd5eTableBrowser"), TEXT("Tables"), LOCTEXT("Table", "Tables"), &Module::OpenTableBrowser, &Module::OpenTableDatasetSettings, &Module::LoadTableDataset),
		Entry(TEXT("Dnd5eLootBrowser"), TEXT("Tables"), LOCTEXT("Loot", "Loot and Treasure"), &Module::OpenLootBrowser, &Module::OpenLootDatasetSettings, &Module::LoadLootDataset),
		Entry(TEXT("Dnd5eDeckBrowser"), TEXT("Tables"), LOCTEXT("Deck", "Decks and Cards"), &Module::OpenDeckBrowser, &Module::OpenDeckDatasetSettings, &Module::LoadDeckDataset),
		Entry(TEXT("Dnd5eRecipeBrowser"), TEXT("Tables"), LOCTEXT("Recipe", "Recipes"), &Module::OpenRecipeBrowser, &Module::OpenRecipeDatasetSettings, &Module::LoadRecipeDataset),
		Entry(TEXT("Dnd5eHomecraftBrowser"), TEXT("Tables"), LOCTEXT("Homecraft", "Homecrafts"), &Module::OpenHomecraftBrowser, &Module::OpenHomecraftDatasetSettings, &Module::LoadHomecraftDataset)
	};
}

void FDnd5eEditorModule::RegisterMenus()
{
	const FToolMenuOwner Owner(this);
	FToolMenuOwnerScoped OwnerScope(Owner);
	UToolMenu* Tools = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	UToolMenu* Library = Tools->AddSubMenu(Owner, "Dnd5e", "Dnd5e", LOCTEXT("Dnd5e", "Dnd5e"),
		LOCTEXT("Dnd5eTip", "Open the library hub, dataset controls and Dnd5e browsers."));
	auto& Commands = Library->FindOrAddSection("Library");
	Commands.AddMenuEntry("Dnd5eLibraryHub", LOCTEXT("Hub", "Library Hub"), LOCTEXT("HubTip", "Find and open any Dnd5e browser."),
		FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenLibraryHub)));
	Commands.AddMenuEntry("Dnd5eLoadAll", LOCTEXT("LoadAll", "Load All Catalogs"),
		LOCTEXT("LoadAllTip", "Load every catalog using each browser's saved dataset selection."),
		FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::LoadLibrary)));
	Commands.AddMenuEntry("Dnd5eLibrarySettings", LOCTEXT("Settings", "Library Settings"), FText::GetEmpty(),
		FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&OpenLibrarySettings)));
	Commands.AddMenuEntry("Dnd5eApplyLibrarySettings", LOCTEXT("Apply", "Apply Library Settings to All Browsers"),
		LOCTEXT("ApplyTip", "Replace each browser's saved file selection with the configured full library."),
		FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&ApplyLibrarySettings)));

	const auto Entries = MakeLibraryEntries();
	for (const FDnd5eLibraryGroup& Group : GetDnd5eLibraryGroups())
	{
		UToolMenu* GroupMenu = Library->AddSubMenu(Owner, "Browsers", Group.Id, Group.Label);
		for (const auto& Entry : Entries)
		{
			if (Entry.GroupId != Group.Id) { continue; }
			UToolMenu* Dataset = GroupMenu->AddSubMenu(Owner, "Datasets", Entry.BrowserId, Entry.Label);
			auto& DatasetCommands = Dataset->FindOrAddSection("Actions");
			DatasetCommands.AddMenuEntry("Open", LOCTEXT("Open", "Open Browser"), FText::GetEmpty(), FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([Action = Entry.OpenBrowser] { Action.ExecuteIfBound(); })));
			DatasetCommands.AddMenuEntry("Load", LOCTEXT("Load", "Load Dataset"), FText::GetEmpty(), FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([Action = Entry.Load] { Action(nullptr); })));
			DatasetCommands.AddMenuEntry("Settings", LOCTEXT("DatasetSettings", "Dataset Settings"), FText::GetEmpty(), FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([Action = Entry.OpenSettings] { Action.ExecuteIfBound(); })));
		}
	}
}

void FDnd5eEditorModule::OpenLibraryHub()
{
	FGlobalTabmanager::Get()->TryInvokeTab(Dnd5eLibraryHubTabName);
}

void FDnd5eEditorModule::LoadLibrary()
{
	OpenLibraryHub();
	if (const auto Hub = LibraryHubWidget.Pin()) { Hub->LoadAll(); }
}

TSharedRef<SDockTab> FDnd5eEditorModule::SpawnLibraryHub(const FSpawnTabArgs& Args)
{
	const auto Hub = SNew(SDnd5eLibraryHub).Entries(MakeLibraryEntries())
		.OnLibrarySettings(FSimpleDelegate::CreateStatic(&OpenLibrarySettings))
		.OnApplyLibrarySettings(FSimpleDelegate::CreateStatic(&ApplyLibrarySettings));
	LibraryHubWidget = Hub;
	TSharedRef<SDockTab> Tab = SNew(SDockTab).TabRole(ETabRole::NomadTab)[Hub];
	LibraryHubTab = Tab;
	return Tab;
}

#undef LOCTEXT_NAMESPACE
