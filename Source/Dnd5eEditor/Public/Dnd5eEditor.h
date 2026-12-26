// Developed by Neko Creative Technologies

#pragma once

#include "Modules/ModuleManager.h"

class FSpawnTabArgs;
class SDockTab;
struct FDnd5eRecordId;
class SDnd5eOriginBrowser;
class SDnd5eClassBrowser;
class SDnd5eBestiaryBrowser;
class SDnd5eSpellBrowser;

class FDnd5eEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	void OpenLifeReference(const FDnd5eRecordId& Target);
	void OpenEncounterCreature(const FDnd5eRecordId& Target);
	bool OpenSpellById(const FDnd5eRecordId& Id);
 void LoadClassDataset();
 void OpenClassDatasetSettings();

 void LoadOriginDataset();
 void OpenOriginDatasetSettings();
 void LoadRewardDataset();
 void LoadFacilityDataset();
 void LoadObjectDataset();
 void LoadTrapHazardDataset();
 void LoadVehicleDataset();
 void LoadDeityDataset();
 void LoadVariantRuleDataset();
 void LoadLifeDataset();
 void LoadEncounterDataset();
 void LoadLootDataset();
 void LoadTableDataset();
 void LoadHomecraftDataset();
 void LoadRecipeDataset();
 void LoadCultBoonDataset();
 void LoadDeckDataset();
 void LoadPsionicDataset();
 void OpenRewardDatasetSettings();
 void OpenFacilityDatasetSettings();
 void OpenObjectDatasetSettings();
 void OpenTrapHazardDatasetSettings();
 void OpenVehicleDatasetSettings();
 void OpenDeityDatasetSettings();
 void OpenVariantRuleDatasetSettings();
 void OpenLifeDatasetSettings();
 void OpenEncounterDatasetSettings();
 void OpenLootDatasetSettings();
 void OpenTableDatasetSettings();
 void OpenHomecraftDatasetSettings();
 void OpenRecipeDatasetSettings();
 void OpenCultBoonDatasetSettings();
 void OpenDeckDatasetSettings();
 void OpenPsionicDatasetSettings();

private:
	void RegisterMenus();
	void OpenDatasetSettings();
	void LoadDataset();
	void OpenItemDatasetSettings();
	void LoadItemDataset();
	void OpenBestiaryDatasetSettings();
	void LoadBestiaryDataset();
	void OpenSpellBrowser();
	TSharedRef<SDockTab> SpawnSpellBrowser(const FSpawnTabArgs& Args);
	TWeakPtr<SDockTab> SpellBrowserTab;
	TWeakPtr<SDnd5eSpellBrowser> SpellBrowserWidget;
	void OpenItemBrowser();
	TSharedRef<SDockTab> SpawnItemBrowser(const FSpawnTabArgs& Args);
	TWeakPtr<SDockTab> ItemBrowserTab;
	void OpenClassBrowser();
 TSharedRef<SDockTab> SpawnClassBrowser(const FSpawnTabArgs& Args);
 TWeakPtr<SDockTab> ClassBrowserTab;
	void OpenOriginBrowser();
 TSharedRef<SDockTab> SpawnOriginBrowser(const FSpawnTabArgs& Args);
 TWeakPtr<SDockTab> OriginBrowserTab;
void OpenRewardBrowser();
void OpenFacilityBrowser();
void OpenObjectBrowser();
void OpenTrapHazardBrowser();
void OpenVehicleBrowser();
void OpenDeityBrowser();
void OpenVariantRuleBrowser();
 void OpenLifeBrowser();
 void OpenEncounterBrowser();
 void OpenLootBrowser();
 void OpenTableBrowser();
 void OpenHomecraftBrowser();
 void OpenRecipeBrowser();
void OpenCultBoonBrowser();
void OpenDeckBrowser();
void OpenPsionicBrowser();
 TSharedRef<SDockTab> SpawnRewardBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnFacilityBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnObjectBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnTrapHazardBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnVehicleBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnDeityBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnVariantRuleBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnLifeBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnEncounterBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnLootBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnTableBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnHomecraftBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnRecipeBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnCultBoonBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnDeckBrowser(const FSpawnTabArgs& Args);
 TSharedRef<SDockTab> SpawnPsionicBrowser(const FSpawnTabArgs& Args);
 TWeakPtr<SDockTab> RewardBrowserTab;
 TWeakPtr<SDockTab> FacilityBrowserTab;
 TWeakPtr<SDockTab> ObjectBrowserTab;
 TWeakPtr<SDockTab> TrapHazardBrowserTab;
 TWeakPtr<SDockTab> VehicleBrowserTab;
 TWeakPtr<SDockTab> DeityBrowserTab;
 TWeakPtr<SDockTab> VariantRuleBrowserTab;
 TWeakPtr<SDockTab> LifeBrowserTab;
 TWeakPtr<SDockTab> EncounterBrowserTab;
 TWeakPtr<SDockTab> LootBrowserTab;
 TWeakPtr<SDockTab> TableBrowserTab;
 TWeakPtr<SDockTab> HomecraftBrowserTab;
 TWeakPtr<SDockTab> RecipeBrowserTab;
 TWeakPtr<SDockTab> CultBoonBrowserTab;
 TWeakPtr<SDockTab> DeckBrowserTab;
 TWeakPtr<SDockTab> PsionicBrowserTab;
	bool bEditorUiRegistered = false;
	void OpenBestiaryBrowser();
	TSharedRef<SDockTab> SpawnBestiaryBrowser(const FSpawnTabArgs& Args);
	TWeakPtr<SDockTab> BestiaryBrowserTab;
	TWeakPtr<SDnd5eBestiaryBrowser> BestiaryWidget;
 TWeakPtr<SDnd5eClassBrowser> LifeClassWidget;
 TWeakPtr<SDnd5eOriginBrowser> LifeOriginWidget;
};