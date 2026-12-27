// Developed by Neko Creative Technologies

#include "Dnd5eEditor.h"
#include "Browser/Loot/SDnd5eLootBrowser.h"
#include "Settings/Volume/Dnd5eEditorVolumeDatasetSettings.h"
#include "Settings/Life/Dnd5eEditorLifeDatasetSettings.h"
#include "Settings/Encounter/Dnd5eEditorEncounterDatasetSettings.h"
#include "Settings/Loot/Dnd5eEditorLootDatasetSettings.h"
#include "Subsystems/Volume/Dnd5eEditorVolumeDatasetSubsystem.h"
#include "Subsystems/Life/Dnd5eEditorLifeDatasetSubsystem.h"
#include "Subsystems/Encounter/Dnd5eEditorEncounterDatasetSubsystem.h"
#include "Subsystems/Loot/Dnd5eEditorLootDatasetSubsystem.h"
#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Commands/UIAction.h"
#include "ISettingsModule.h"
#include "MessageLogModule.h"
#include "Logging/MessageLog.h"
#include "Settings/Dnd5eEditorDatasetSettings.h"
#include "Settings/Dnd5eEditorLibrarySettings.h"
#include "Subsystems/Dnd5eEditorDatasetSubsystem.h"
#include "Textures/SlateIcon.h"
#include "ToolMenu.h"
#include "ToolMenuSection.h"
#include "Browser/SDnd5eSpellBrowser.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SNullWidget.h"
#include "ToolMenus.h"
#include "Settings/Dnd5eEditorItemDatasetSettings.h"
#include "Subsystems/Dnd5eEditorItemDatasetSubsystem.h"
#include "Browser/SDnd5eItemBrowser.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "Settings/Dnd5eEditorBestiaryDatasetSettings.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Browser/Bestiary/SDnd5eBestiaryBrowser.h"
#include "Browser/Classes/SDnd5eClassBrowser.h"
#include "Settings/Classes/Dnd5eEditorClassDatasetSettings.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Browser/Origins/SDnd5eOriginBrowser.h"
#include "Settings/Origins/Dnd5eEditorOriginDatasetSettings.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Browser/Rewards/SDnd5eRewardBrowser.h"
#include "Settings/Rewards/Dnd5eEditorRewardDatasetSettings.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Browser/Bastions/SDnd5eFacilityBrowser.h"
#include "Browser/Objects/SDnd5eObjectBrowser.h"
#include "Browser/TrapsHazards/SDnd5eTrapHazardBrowser.h"
#include "Browser/Vehicles/SDnd5eVehicleBrowser.h"
#include "Browser/Deities/SDnd5eDeityBrowser.h"
#include "Browser/VariantRules/SDnd5eVariantRuleBrowser.h"
#include "Dnd5eTags.h"
#include "Browser/Volume/SDnd5eVolumeBrowser.h"
#include "Browser/Life/SDnd5eLifeBrowser.h"
#include "Browser/Encounter/SDnd5eEncounterBrowser.h"
#include "Browser/Loot/SDnd5eLootBrowser.h"
#include "Browser/Tables/SDnd5eTableBrowser.h"
#include "Browser/Homecrafts/SDnd5eHomecraftBrowser.h"
#include "Browser/Recipes/SDnd5eRecipeBrowser.h"
#include "Browser/CultsBoons/SDnd5eCultBoonBrowser.h"
#include "Browser/Decks/SDnd5eDeckBrowser.h"
#include "Settings/Bastions/Dnd5eEditorFacilityDatasetSettings.h"
#include "Settings/Objects/Dnd5eEditorObjectDatasetSettings.h"
#include "Settings/TrapsHazards/Dnd5eEditorTrapHazardDatasetSettings.h"
#include "Settings/Vehicles/Dnd5eEditorVehicleDatasetSettings.h"
#include "Settings/Deities/Dnd5eEditorDeityDatasetSettings.h"
#include "Settings/VariantRules/Dnd5eEditorVariantRuleDatasetSettings.h"
#include "Settings/Tables/Dnd5eEditorTableDatasetSettings.h"
#include "Settings/Homecrafts/Dnd5eEditorHomecraftDatasetSettings.h"
#include "Settings/Recipes/Dnd5eEditorRecipeDatasetSettings.h"
#include "Settings/CultsBoons/Dnd5eEditorCultBoonDatasetSettings.h"
#include "Settings/Decks/Dnd5eEditorDeckDatasetSettings.h"
#include "Subsystems/Bastions/Dnd5eEditorFacilityDatasetSubsystem.h"
#include "Subsystems/Objects/Dnd5eEditorObjectDatasetSubsystem.h"
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Subsystems/Deities/Dnd5eEditorDeityDatasetSubsystem.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Subsystems/Homecrafts/Dnd5eEditorHomecraftDatasetSubsystem.h"
#include "Subsystems/Recipes/Dnd5eEditorRecipeDatasetSubsystem.h"
#include "Subsystems/CultsBoons/Dnd5eEditorCultBoonDatasetSubsystem.h"
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Browser/Psionics/SDnd5ePsionicBrowser.h"
#include "Settings/Psionics/Dnd5eEditorPsionicDatasetSettings.h"
#include "Subsystems/Psionics/Dnd5eEditorPsionicDatasetSubsystem.h"

#define LOCTEXT_NAMESPACE "Dnd5eEditor"

namespace
{
    const FName DatasetLogName(TEXT("Dnd5eDataset"));
    const FName SpellBrowserTabName(TEXT("Dnd5eSpellBrowser"));
    const FName ItemBrowserTabName(TEXT("Dnd5eItemBrowser"));
    const FName BestiaryBrowserTabName(TEXT("Dnd5eBestiaryBrowser"));
    const FName ClassBrowserTabName(TEXT("Dnd5eClassBrowser"));
    const FName OriginBrowserTabName(TEXT("Dnd5eOriginBrowser"));
    const FName RewardBrowserTabName(TEXT("Dnd5eRewardBrowser"));
    const FName FacilityBrowserTabName(TEXT("Dnd5eFacilityBrowser"));
    const FName ObjectBrowserTabName(TEXT("Dnd5eObjectBrowser"));
    const FName TrapHazardBrowserTabName(TEXT("Dnd5eTrapHazardBrowser"));
    const FName VehicleBrowserTabName(TEXT("Dnd5eVehicleBrowser"));
    const FName DeityBrowserTabName(TEXT("Dnd5eDeityBrowser"));
    const FName VariantRuleBrowserTabName(TEXT("Dnd5eVariantRuleBrowser"));
    const FName VolumeBrowserTabName(TEXT("Dnd5eVolumeBrowser"));
    const FName LifeBrowserTabName(TEXT("Dnd5eLifeBrowser"));
    const FName EncounterBrowserTabName(TEXT("Dnd5eEncounterBrowser"));
    const FName LootBrowserTabName(TEXT("Dnd5eLootBrowser"));
    const FName TableBrowserTabName(TEXT("Dnd5eTableBrowser"));
    const FName HomecraftBrowserTabName(TEXT("Dnd5eHomecraftBrowser"));
    const FName RecipeBrowserTabName(TEXT("Dnd5eRecipeBrowser"));
    const FName CultBoonBrowserTabName(TEXT("Dnd5eCultBoonBrowser"));
    const FName DeckBrowserTabName(TEXT("Dnd5eDeckBrowser"));
    const FName PsionicBrowserTabName(TEXT("Dnd5ePsionicBrowser"));

    void WriteDatasetDiagnostics(FMessageLog& Log, const TArray<FDnd5eDiagnostic>& Diagnostics)
    {
        for (const FDnd5eDiagnostic& Diagnostic : Diagnostics)
        {
            FString Message = FString::Printf(TEXT("[%s] %s"), *Diagnostic.Code.ToString(), *Diagnostic.Message);
            if (!Diagnostic.RelativeFilePath.IsEmpty()) { Message += TEXT(" | ") + Diagnostic.RelativeFilePath; }
            if (!Diagnostic.JsonPointer.IsEmpty()) { Message += TEXT(" ") + Diagnostic.JsonPointer; }
            const FText Text = FText::FromString(Message);
            if (Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error) { Log.Error(Text); }
            else if (Diagnostic.Severity == EDnd5eDiagnosticSeverity::Warning) { Log.Warning(Text); }
            else { Log.Info(Text); }
        }
    }
}

void FDnd5eEditorModule::StartupModule()
{
    if (IsRunningCommandlet() || !FSlateApplication::IsInitialized()) { return; }
    FMessageLogModule& MessageLog = FModuleManager::LoadModuleChecked<FMessageLogModule>("MessageLog");
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(SpellBrowserTabName, FOnSpawnTab::CreateRaw(this, &FDnd5eEditorModule::SpawnSpellBrowser))
        .SetDisplayName(LOCTEXT("BrowserTabTitle", "Dnd5e Spell Browser"))
        .SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(ItemBrowserTabName,
        FOnSpawnTab::CreateRaw(this, &FDnd5eEditorModule::SpawnItemBrowser))
        .SetDisplayName(LOCTEXT("ItemBrowserTitle", "Dnd5e Item Browser"))
        .SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(BestiaryBrowserTabName,
        FOnSpawnTab::CreateRaw(this, &FDnd5eEditorModule::SpawnBestiaryBrowser))
        .SetDisplayName(LOCTEXT("BestiaryBrowserTitle", "Dnd5e Bestiary Browser"))
        .SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(ClassBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnClassBrowser))
        .SetDisplayName(LOCTEXT("ClassBrowserTitle","Dnd5e Class Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(OriginBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnOriginBrowser))
        .SetDisplayName(LOCTEXT("OriginBrowserTitle","Dnd5e Species and Backgrounds")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(RewardBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnRewardBrowser))
        .SetDisplayName(LOCTEXT("RewardBrowserTitle","Dnd5e Reward Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(FacilityBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnFacilityBrowser))
        .SetDisplayName(LOCTEXT("FacilityBrowserTitle","Dnd5e Bastions Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(ObjectBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnObjectBrowser))
        .SetDisplayName(LOCTEXT("ObjectBrowserTitle","Dnd5e Objects Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TrapHazardBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnTrapHazardBrowser))
        .SetDisplayName(LOCTEXT("TrapHazardBrowserTitle","Dnd5e Traps and Hazards Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(VehicleBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnVehicleBrowser))
        .SetDisplayName(LOCTEXT("VehicleBrowserTitle","Dnd5e Vehicles Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(DeityBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnDeityBrowser))
        .SetDisplayName(LOCTEXT("DeityBrowserTitle","Dnd5e Deities Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(VariantRuleBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnVariantRuleBrowser))
        .SetDisplayName(LOCTEXT("VariantRuleBrowserTitle","Dnd5e Variant Rules Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(VolumeBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnVolumeBrowser))
        .SetDisplayName(LOCTEXT("VolumeBrowserTitle","Dnd5e Books and Adventures Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(LifeBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnLifeBrowser))
        .SetDisplayName(LOCTEXT("LifeBrowserTitle","Dnd5e Names and Life History Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(EncounterBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnEncounterBrowser))
        .SetDisplayName(LOCTEXT("EncounterBrowserTitle","Dnd5e Random Encounter Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(LootBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnLootBrowser))
        .SetDisplayName(LOCTEXT("LootBrowserTitle","Dnd5e Loot and Treasure Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TableBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnTableBrowser))
        .SetDisplayName(LOCTEXT("TableBrowserTitle","Dnd5e Tables Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(HomecraftBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnHomecraftBrowser))
        .SetDisplayName(LOCTEXT("HomecraftBrowserTitle","Dnd5e Homecrafts Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(RecipeBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnRecipeBrowser))
        .SetDisplayName(LOCTEXT("RecipeBrowserTitle","Dnd5e Recipes Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(CultBoonBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnCultBoonBrowser))
        .SetDisplayName(LOCTEXT("CultBoonBrowserTitle","Dnd5e Cults and Boons Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(DeckBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnDeckBrowser))
        .SetDisplayName(LOCTEXT("DeckBrowserTitle","Dnd5e Decks and Cards Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FGlobalTabmanager::Get()->RegisterNomadTabSpawner(PsionicBrowserTabName,FOnSpawnTab::CreateRaw(this,&FDnd5eEditorModule::SpawnPsionicBrowser))
        .SetDisplayName(LOCTEXT("PsionicBrowserTitle","Dnd5e Psionics Browser")).SetMenuType(ETabSpawnerMenuType::Hidden);
    FMessageLogInitializationOptions Options;
    Options.bShowPages = true;
    Options.bAllowClear = true;
    MessageLog.RegisterLogListing(DatasetLogName, LOCTEXT("DatasetLog", "Dnd5e Dataset"), Options);
    UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FDnd5eEditorModule::RegisterMenus));
    bEditorUiRegistered = true;
}

void FDnd5eEditorModule::ShutdownModule()
{
    if (!bEditorUiRegistered) { return; }
    if (FSlateApplication::IsInitialized())
    {
        if (TSharedPtr<SDockTab> Tab = SpellBrowserTab.Pin())
        {
            Tab->SetContent(SNullWidget::NullWidget);
            Tab->RequestCloseTab();
        }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(SpellBrowserTabName);

        if (TSharedPtr<SDockTab> Tab = ItemBrowserTab.Pin())
        {
            Tab->SetContent(SNullWidget::NullWidget);
            Tab->RequestCloseTab();
        }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(ItemBrowserTabName);

        if (TSharedPtr<SDockTab> Tab = BestiaryBrowserTab.Pin())
        {
            Tab->SetContent(SNullWidget::NullWidget);
            Tab->RequestCloseTab();
        }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BestiaryBrowserTabName);
        if (TSharedPtr<SDockTab> Tab=ClassBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(ClassBrowserTabName);
        if (TSharedPtr<SDockTab> Tab=OriginBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(OriginBrowserTabName);
        if (TSharedPtr<SDockTab> Tab=RewardBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(RewardBrowserTabName);
        if (TSharedPtr<SDockTab> Tab=FacilityBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(FacilityBrowserTabName);
        if (TSharedPtr<SDockTab> Tab=ObjectBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=TrapHazardBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=VehicleBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=DeityBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=VariantRuleBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=VolumeBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=LifeBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=EncounterBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=LootBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=TableBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=HomecraftBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=RecipeBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=CultBoonBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        if (TSharedPtr<SDockTab> Tab=DeckBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(ObjectBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TrapHazardBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(VehicleBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(DeityBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(VariantRuleBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(VolumeBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(LifeBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(EncounterBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(LootBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TableBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(HomecraftBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(RecipeBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(CultBoonBrowserTabName);
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(DeckBrowserTabName);
        if (TSharedPtr<SDockTab> Tab=PsionicBrowserTab.Pin()) { Tab->SetContent(SNullWidget::NullWidget);Tab->RequestCloseTab(); }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(PsionicBrowserTabName);
    }
    LifeClassWidget.Reset();
    ClassBrowserTab.Reset();
    LifeOriginWidget.Reset();
    OriginBrowserTab.Reset();
    RewardBrowserTab.Reset();
    FacilityBrowserTab.Reset();
    ObjectBrowserTab.Reset();
    TrapHazardBrowserTab.Reset();
    VehicleBrowserTab.Reset();
    DeityBrowserTab.Reset();
    VariantRuleBrowserTab.Reset();
    VolumeBrowserTab.Reset();
    LifeBrowserTab.Reset();
    EncounterBrowserTab.Reset();
    LootBrowserTab.Reset();
    TableBrowserTab.Reset();
    HomecraftBrowserTab.Reset();
    RecipeBrowserTab.Reset();
    CultBoonBrowserTab.Reset();
    DeckBrowserTab.Reset();
    PsionicBrowserTab.Reset();
    BestiaryWidget.Reset();
    BestiaryBrowserTab.Reset();
    SpellBrowserTab.Reset();
    SpellBrowserWidget.Reset();
    if (FModuleManager::Get().IsModuleLoaded("ToolMenus"))
    {
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
    }

    if (FMessageLogModule* MessageLog = FModuleManager::GetModulePtr<FMessageLogModule>("MessageLog"))
    {
        MessageLog->UnregisterLogListing(DatasetLogName);
    }
    bEditorUiRegistered = false;
}

void FDnd5eEditorModule::RegisterMenus()
{
    FToolMenuOwnerScoped Owner(this);
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
    FToolMenuSection& Section = Menu->FindOrAddSection("Dnd5e");
    Section.AddMenuEntry("Dnd5eLibrarySettings", LOCTEXT("LibrarySettings", "Dnd5e Library Settings"),
        LOCTEXT("LibrarySettingsTip", "Choose one local data directory, namespace and artwork root for all Dnd5e browsers."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([]()
        {
            const auto* Settings = GetDefault<UDnd5eEditorLibrarySettings>();
            FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer(
                Settings->GetContainerName(), Settings->GetCategoryName(), Settings->GetSectionName());
        })));
    Section.AddMenuEntry("Dnd5eApplyLibrarySettings", LOCTEXT("ApplyLibrary", "Apply Dnd5e Library Settings to All Browsers"),
        LOCTEXT("ApplyLibraryTip", "Replace the saved dataset selections with the configured full library. Use each browser's Load action to refresh its records."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([]()
        {
            FMessageLog Log(DatasetLogName);
            Log.SuppressLoggingToOutputLog();
            Log.NewPage(LOCTEXT("ApplyLibraryPage", "Dnd5e library settings"));
            FText Error;
            if (GetMutableDefault<UDnd5eEditorLibrarySettings>()->ApplyToBrowsers(Error))
            {
                Log.Info(LOCTEXT("LibraryApplied", "Saved the library selection for all Dnd5e browsers. Use the Load action for each browser you want to inspect."));
            }
            else
            {
                Log.Error(Error);
            }
            Log.Open(EMessageSeverity::Info, true);
        })));
    Section.AddMenuEntry("Dnd5eClassDatasetSettings",LOCTEXT("ClassSettings","Dnd5e Class Dataset Settings"),LOCTEXT("ClassSettingsTip","Choose a local class directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenClassDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadClassDataset",LOCTEXT("LoadClasses","Load Dnd5e Class Dataset"),LOCTEXT("LoadClassesTip","Load the selected class index and optional lore."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadClassDataset)));
    Section.AddMenuEntry("Dnd5eClassBrowser",LOCTEXT("ClassBrowser","Dnd5e Class Browser"),LOCTEXT("ClassBrowserTip","Inspect classes, subclasses, progression tables and features."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenClassBrowser)));
    Section.AddMenuEntry("Dnd5eOriginDatasetSettings",LOCTEXT("OriginSettings","Dnd5e Origins Dataset Settings"),LOCTEXT("OriginSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenOriginDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadOriginDataset",LOCTEXT("LoadOrigins","Load Dnd5e Origins Dataset"),LOCTEXT("LoadOriginsTip","Load the selected species and backgrounds and optional lore."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadOriginDataset)));
    Section.AddMenuEntry("Dnd5eOriginBrowser",LOCTEXT("OriginBrowser","Dnd5e Species and Backgrounds"),LOCTEXT("OriginBrowserTip","Inspect species, subraces, backgrounds and their grants."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenOriginBrowser)));
    Section.AddMenuEntry("Dnd5eRewardDatasetSettings",LOCTEXT("RewardSettings","Dnd5e Reward Dataset Settings"),LOCTEXT("RewardSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenRewardDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadRewardDataset",LOCTEXT("LoadRewards","Load Dnd5e Reward Dataset"),LOCTEXT("LoadRewardsTip","Load the selected rewards and optional lore."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadRewardDataset)));
    Section.AddMenuEntry("Dnd5eRewardBrowser",LOCTEXT("RewardBrowser","Dnd5e Reward Browser"),LOCTEXT("RewardBrowserTip","Inspect rewards, spell grants and reprints."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenRewardBrowser)));
    Section.AddMenuEntry("Dnd5eFacilityDatasetSettings",LOCTEXT("FacilitySettings","Dnd5e Bastion Dataset Settings"),LOCTEXT("FacilitySettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenFacilityDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadFacilityDataset",LOCTEXT("LoadBastions","Load Dnd5e Bastion Dataset"),LOCTEXT("LoadBastionsTip","Load facilities, optional lore, artwork and reward definitions."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadFacilityDataset)));
    Section.AddMenuEntry("Dnd5eFacilityBrowser",LOCTEXT("FacilityBrowser","Dnd5e Bastions Browser"),LOCTEXT("FacilityBrowserTip","Inspect facilities, requirements, staffing, orders and rewards."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenFacilityBrowser)));
    Section.AddMenuEntry("Dnd5eObjectDatasetSettings",LOCTEXT("ObjectSettings","Dnd5e Object Dataset Settings"),LOCTEXT("ObjectSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenObjectDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadObjectDataset",LOCTEXT("LoadObjects","Load Dnd5e Object Dataset"),LOCTEXT("LoadObjectsTip","Load objects and optional supplementary artwork."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadObjectDataset)));
    Section.AddMenuEntry("Dnd5eObjectBrowser",LOCTEXT("ObjectBrowser","Dnd5e Objects Browser"),LOCTEXT("ObjectBrowserTip","Inspect object statistics, actions, images and reprints."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenObjectBrowser)));
    Section.AddMenuEntry("Dnd5eTrapHazardDatasetSettings",LOCTEXT("TrapHazardSettings","Dnd5e Traps and Hazards Dataset Settings"),LOCTEXT("TrapHazardSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenTrapHazardDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadTrapHazardDataset",LOCTEXT("LoadTrapsHazards","Load Dnd5e Traps and Hazards Dataset"),LOCTEXT("LoadTrapsHazardsTip","Load traps and hazards and optional supplementary artwork."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadTrapHazardDataset)));
    Section.AddMenuEntry("Dnd5eTrapHazardBrowser",LOCTEXT("TrapHazardBrowser","Dnd5e Traps and Hazards Browser"),LOCTEXT("TrapHazardBrowserTip","Inspect trap triggers, hazard ratings, images and reprints."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenTrapHazardBrowser)));
    Section.AddMenuEntry("Dnd5eVehicleDatasetSettings",LOCTEXT("VehicleSettings","Dnd5e Vehicles Dataset Settings"),LOCTEXT("VehicleSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenVehicleDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadVehicleDataset",LOCTEXT("LoadVehicles","Load Dnd5e Vehicles Dataset"),LOCTEXT("LoadVehiclesTip","Load vehicles and upgrades with optional artwork."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadVehicleDataset)));
    Section.AddMenuEntry("Dnd5eVehicleBrowser",LOCTEXT("VehicleBrowser","Dnd5e Vehicles Browser"),LOCTEXT("VehicleBrowserTip","Inspect vehicles, components, deck maps and upgrades."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenVehicleBrowser)));
    Section.AddMenuEntry("Dnd5eDeityDatasetSettings",LOCTEXT("DeitySettings","Dnd5e Deities Dataset Settings"),LOCTEXT("DeitySettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenDeityDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadDeityDataset",LOCTEXT("LoadDeities","Load Dnd5e Deities Dataset"),LOCTEXT("LoadDeitiesTip","Load deities and optional piety rewards."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadDeityDataset)));
    Section.AddMenuEntry("Dnd5eDeityBrowser",LOCTEXT("DeityBrowser","Dnd5e Deities Browser"),LOCTEXT("DeityBrowserTip","Inspect pantheons, domains, holy symbols and piety rewards."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenDeityBrowser)));
    Section.AddMenuEntry("Dnd5eVariantRuleDatasetSettings",LOCTEXT("VariantRuleSettings","Dnd5e Variant Rules Dataset Settings"),LOCTEXT("VariantRuleSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenVariantRuleDatasetSettings)));
    Section.AddMenuEntry("Dnd5eVolumeDatasetSettings",LOCTEXT("VolumeSettings","Dnd5e Books and Adventures Dataset Settings"),LOCTEXT("VolumeSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenVolumeDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLifeDatasetSettings",LOCTEXT("LifeSettings","Dnd5e Life Dataset Settings"),LOCTEXT("LifeSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenLifeDatasetSettings)));
    Section.AddMenuEntry("Dnd5eEncounterDatasetSettings",LOCTEXT("EncounterSettings","Dnd5e Encounter Dataset Settings"),LOCTEXT("EncounterSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenEncounterDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLootDatasetSettings",LOCTEXT("LootSettings","Dnd5e Loot Dataset Settings"),LOCTEXT("LootSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenLootDatasetSettings)));
    Section.AddMenuEntry("Dnd5eTableDatasetSettings",LOCTEXT("TableSettings","Dnd5e Tables Dataset Settings"),LOCTEXT("TableSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenTableDatasetSettings)));
    Section.AddMenuEntry("Dnd5eHomecraftDatasetSettings",LOCTEXT("HomecraftSettings","Dnd5e Homecrafts Dataset Settings"),LOCTEXT("HomecraftSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenHomecraftDatasetSettings)));
    Section.AddMenuEntry("Dnd5eRecipeDatasetSettings",LOCTEXT("RecipeSettings","Dnd5e Recipes Dataset Settings"),LOCTEXT("RecipeSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenRecipeDatasetSettings)));
    Section.AddMenuEntry("Dnd5eCultBoonDatasetSettings",LOCTEXT("CultBoonSettings","Dnd5e Cults and Boons Dataset Settings"),LOCTEXT("CultBoonSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenCultBoonDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadVariantRuleDataset",LOCTEXT("LoadVariantRules","Load Dnd5e Variant Rules Dataset"),LOCTEXT("LoadVariantRulesTip","Load the local rule publications and reprints."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadVariantRuleDataset)));
    Section.AddMenuEntry("Dnd5eLoadTableDataset",LOCTEXT("LoadTables","Load Dnd5e Tables Dataset"),LOCTEXT("LoadTablesTip","Load tables and the optional generated table index."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadTableDataset)));
    Section.AddMenuEntry("Dnd5eLoadHomecraftDataset",LOCTEXT("LoadHomecrafts","Load Dnd5e Homecrafts Dataset"),LOCTEXT("LoadHomecraftsTip","Load homecrafts and optional text and artwork."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadHomecraftDataset)));
    Section.AddMenuEntry("Dnd5eLoadRecipeDataset",LOCTEXT("LoadRecipes","Load Dnd5e Recipes Dataset"),LOCTEXT("LoadRecipesTip","Load recipes and optional text and artwork."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadRecipeDataset)));
    Section.AddMenuEntry("Dnd5eLoadCultBoonDataset",LOCTEXT("LoadCultsBoons","Load Dnd5e Cults and Boons Dataset"),LOCTEXT("LoadCultsBoonsTip","Load cults, boons and their reprint links."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadCultBoonDataset)));
    Section.AddMenuEntry("Dnd5eVariantRuleBrowser",LOCTEXT("VariantRuleBrowser","Dnd5e Variant Rules Browser"),LOCTEXT("VariantRuleBrowserTip","Browse rule descriptions, tables, illustrations and related publications."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenVariantRuleBrowser)));
    Section.AddMenuEntry("Dnd5eVolumeBrowser",LOCTEXT("VolumeBrowser","Dnd5e Books and Adventures Browser"),LOCTEXT("VolumeBrowserTip","Read chapters, search sections and inspect maps."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenVolumeBrowser)));
    Section.AddMenuEntry("Dnd5eLifeBrowser",LOCTEXT("LifeBrowser","Dnd5e Names and Life History Browser"),LOCTEXT("LifeBrowserTip","Inspect name ranges, character histories and trinkets."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenLifeBrowser)));
    Section.AddMenuEntry("Dnd5eEncounterBrowser",LOCTEXT("EncounterBrowser","Dnd5e Random Encounter Browser"),LOCTEXT("EncounterBrowserTip","Inspect roll ranges, dispositions and Bestiary links."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenEncounterBrowser)));
    Section.AddMenuEntry("Dnd5eLootBrowser",LOCTEXT("LootBrowser","Dnd5e Loot and Treasure Browser"),LOCTEXT("LootBrowserTip","Inspect treasure bands, coins, valuables and magic item choices."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenLootBrowser)));
    Section.AddMenuEntry("Dnd5eTableBrowser",LOCTEXT("TableBrowser","Dnd5e Tables Browser"),LOCTEXT("TableBrowserTip","Inspect tables, groups, chapter locations and references."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenTableBrowser)));
    Section.AddMenuEntry("Dnd5eHomecraftBrowser",LOCTEXT("HomecraftBrowser","Dnd5e Homecrafts Browser"),LOCTEXT("HomecraftBrowserTip","Inspect sizes, hooks, materials and crochet instructions."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenHomecraftBrowser)));
    Section.AddMenuEntry("Dnd5eRecipeBrowser",LOCTEXT("RecipeBrowser","Dnd5e Recipes Browser"),LOCTEXT("RecipeBrowserTip","Inspect ingredients, yields, equipment and cooking instructions."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenRecipeBrowser)));
    Section.AddMenuEntry("Dnd5eCultBoonBrowser",LOCTEXT("CultBoonBrowser","Dnd5e Cults and Boons Browser"),LOCTEXT("CultBoonBrowserTip","Inspect cult goals, typical cultists, ability adjustments and signature spells."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenCultBoonBrowser)));
    Section.AddMenuEntry("Dnd5eDeckDatasetSettings",LOCTEXT("DeckSettings","Dnd5e Decks and Cards Dataset Settings"),LOCTEXT("DeckSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenDeckDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadDeckDataset",LOCTEXT("LoadDecks","Load Dnd5e Decks and Cards Dataset"),LOCTEXT("LoadDecksTip","Load decks, ordered card lists and spreads."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadDeckDataset)));
    Section.AddMenuEntry("Dnd5eDeckBrowser",LOCTEXT("DeckBrowser","Dnd5e Decks and Cards Browser"),LOCTEXT("DeckBrowserTip","Inspect card faces, backs, membership and spreads."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenDeckBrowser)));
    Section.AddMenuEntry("Dnd5ePsionicDatasetSettings",LOCTEXT("PsionicSettings","Dnd5e Psionic Dataset Settings"),LOCTEXT("PsionicSettingsTip","Choose a local data directory and publication namespace."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenPsionicDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadPsionicDataset",LOCTEXT("LoadPsionics","Load Dnd5e Psionic Dataset"),LOCTEXT("LoadPsionicsTip","Load disciplines and talents from the selected local directory."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::LoadPsionicDataset)));
    Section.AddMenuEntry("Dnd5ePsionicBrowser",LOCTEXT("PsionicBrowser","Dnd5e Psionics Browser"),LOCTEXT("PsionicBrowserTip","Inspect talents, disciplines, psychic focus and mode costs."),FSlateIcon(),FUIAction(FExecuteAction::CreateRaw(this,&FDnd5eEditorModule::OpenPsionicBrowser)));
    Section.AddMenuEntry("Dnd5eDatasetSettings",
        LOCTEXT("Settings", "Dnd5e Dataset Settings"),
        LOCTEXT("SettingsTip", "Choose external dataset files and remember this local selection."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadDataset",
        LOCTEXT("Load", "Load Dnd5e Dataset"),
        LOCTEXT("LoadTip", "Load the selected files into the editor catalog and show diagnostics."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::LoadDataset)));
    Section.AddMenuEntry("Dnd5eSpellBrowser",
        LOCTEXT("Browser", "Dnd5e Spell Browser"),
        LOCTEXT("BrowserTip", "Search and inspect spells in the current editor catalog."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenSpellBrowser)));
    Section.AddMenuEntry("Dnd5eItemDatasetSettings",
        LOCTEXT("ItemDatasetSettings", "Dnd5e Item Dataset Settings"),
        LOCTEXT("ItemDatasetSettingsTip", "Choose the local files for the item and definition catalogs."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenItemDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadItemDataset",
        LOCTEXT("LoadItemDataset", "Load Dnd5e Item Dataset"),
        LOCTEXT("LoadItemDatasetTip", "Load the selected item dataset and show its diagnostics."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::LoadItemDataset)));
    Section.AddMenuEntry("Dnd5eItemBrowser", LOCTEXT("ItemBrowser", "Dnd5e Item Browser"),
        LOCTEXT("ItemBrowserTip", "Search and inspect items and groups in the current editor catalog."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenItemBrowser)));
    Section.AddMenuEntry("Dnd5eBestiaryDatasetSettings",
        LOCTEXT("BestiaryDatasetSettings", "Dnd5e Bestiary Dataset Settings"),
        LOCTEXT("BestiaryDatasetSettingsTip", "Choose the local Bestiary directory and optional template."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenBestiaryDatasetSettings)));
    Section.AddMenuEntry("Dnd5eLoadBestiaryDataset",
        LOCTEXT("LoadBestiaryDataset", "Load Dnd5e Bestiary Dataset"),
        LOCTEXT("LoadBestiaryDatasetTip", "Load the local Bestiary index and show diagnostics."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::LoadBestiaryDataset)));
    Section.AddMenuEntry("Dnd5eBestiaryBrowser",
        LOCTEXT("BestiaryBrowserMenu", "Dnd5e Bestiary Browser"),
        LOCTEXT("BestiaryBrowserTip", "Search the active Bestiary catalog and view creature stat blocks."),
        FSlateIcon(), FUIAction(FExecuteAction::CreateRaw(this, &FDnd5eEditorModule::OpenBestiaryBrowser)));
}

void FDnd5eEditorModule::OpenDatasetSettings()
{
    const auto* Settings = GetDefault<UDnd5eEditorDatasetSettings>();
    FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer(Settings->GetContainerName(), Settings->GetCategoryName(), Settings->GetSectionName());
}

void FDnd5eEditorModule::LoadDataset()
{
    FMessageLog Log(DatasetLogName);
    Log.SuppressLoggingToOutputLog();
    Log.NewPage(LOCTEXT("LoadPage", "Dataset load"));
    auto* Subsystem = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorDatasetSubsystem>() : nullptr;
    if (!Subsystem)
    {
        Log.Error(LOCTEXT("Unavailable", "The editor dataset service is unavailable."));
        Log.Open(EMessageSeverity::Info, true);
        return;
    }
    auto* Settings = GetMutableDefault<UDnd5eEditorDatasetSettings>();
    Settings->SaveConfig();
    const auto Request = Settings->MakeLoadRequest();
    const auto& Result = Subsystem->LoadSelection(Request);
    if (Result.Status == EDnd5eJsonReadStatus::Success)
    {
        Log.Info(FText::Format(LOCTEXT("Loaded", "Loaded {0} spell records. Diagnostics: {1}."), FText::AsNumber(Result.SpellCount), FText::AsNumber(Result.Diagnostics.Num())));
    }
    else
    {
        Log.Error(FText::Format(LOCTEXT("Failed", "Load failed. The active editor catalog still contains {0} spell records."), FText::AsNumber(Subsystem->GetSpellCount())));
    }
    WriteDatasetDiagnostics(Log, Result.Diagnostics);
    Log.Open(EMessageSeverity::Info, true);
}

void FDnd5eEditorModule::OpenItemDatasetSettings()
{
    const auto* Settings = GetDefault<UDnd5eEditorItemDatasetSettings>();
    FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer(
        Settings->GetContainerName(), Settings->GetCategoryName(), Settings->GetSectionName());
}

void FDnd5eEditorModule::LoadItemDataset()
{
    FMessageLog Log(DatasetLogName);
    Log.SuppressLoggingToOutputLog();
    Log.NewPage(LOCTEXT("ItemLoadPage", "Item dataset load"));
    auto* Subsystem = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorItemDatasetSubsystem>() : nullptr;
    if (!Subsystem)
    {
        Log.Error(LOCTEXT("ItemDatasetUnavailable", "The editor item dataset service is unavailable."));
        Log.Open(EMessageSeverity::Info, true);
        return;
    }

    auto* Settings = GetMutableDefault<UDnd5eEditorItemDatasetSettings>();
    Settings->SaveConfig();
    const auto& Result = Subsystem->LoadSelection(Settings->MakeLoadRequest());
    if (Result.Status == EDnd5eJsonReadStatus::Success)
    {
        Log.Info(FText::Format(LOCTEXT("ItemsLoaded", "Loaded {0} item records and {1} definitions. Diagnostics: {2}."),
            FText::AsNumber(Result.RecordCount), FText::AsNumber(Result.DefinitionCount),
            FText::AsNumber(Result.Diagnostics.Num())));
    }
    else
    {
        Log.Error(FText::Format(LOCTEXT("ItemsLoadFailed", "Load failed. The active catalogs contain {0} item records and {1} definitions."),
            FText::AsNumber(Subsystem->GetRecordCount()), FText::AsNumber(Subsystem->GetDefinitionCount())));
    }
    WriteDatasetDiagnostics(Log, Result.Diagnostics);
    Log.Open(EMessageSeverity::Info, true);
}

void FDnd5eEditorModule::OpenBestiaryDatasetSettings()
{
    const auto* Settings = GetDefault<UDnd5eEditorBestiaryDatasetSettings>();
    FModuleManager::LoadModuleChecked<ISettingsModule>("Settings").ShowViewer(
        Settings->GetContainerName(), Settings->GetCategoryName(), Settings->GetSectionName());
}

void FDnd5eEditorModule::LoadBestiaryDataset()
{
    FMessageLog Log(DatasetLogName);
    Log.SuppressLoggingToOutputLog();
    Log.NewPage(LOCTEXT("BestiaryLoadPage", "Bestiary dataset load"));

    auto* Subsystem = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>() : nullptr;
    if (!Subsystem)
    {
        Log.Error(LOCTEXT("BestiaryDatasetUnavailable", "The editor Bestiary dataset service is unavailable."));
        Log.Open(EMessageSeverity::Info, true);
        return;
    }

    auto* Settings = GetMutableDefault<UDnd5eEditorBestiaryDatasetSettings>();
    Settings->SaveConfig();
    const auto& Result = Subsystem->LoadSelection(Settings->MakeLoadRequest());
    if (Result.Status == EDnd5eJsonReadStatus::Success)
    {
        Log.Info(FText::Format(LOCTEXT("BestiaryLoaded", "Loaded {0} creature records with {1} diagnostics."),
            FText::AsNumber(Result.CreatureCount), FText::AsNumber(Result.Diagnostics.Num())));
    }
    else
    {
        Log.Error(FText::Format(LOCTEXT("BestiaryLoadFailed", "Load failed. The active catalog contains {0} creature records."),
            FText::AsNumber(Subsystem->GetCreatureCount())));
    }
    WriteDatasetDiagnostics(Log, Result.Diagnostics);
    Log.Open(EMessageSeverity::Info, true);
}

void FDnd5eEditorModule::OpenSpellBrowser()
{
    FGlobalTabmanager::Get()->TryInvokeTab(SpellBrowserTabName);
}

bool FDnd5eEditorModule::OpenSpellById(const FDnd5eRecordId& Id)
{
    const auto* Session = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorDatasetSubsystem>() : nullptr;
    const auto* Catalog = Session ? Session->GetCatalog() : nullptr;
    FDnd5eSpell Record;
    if (!Catalog || !Catalog->TryGetSpell(Id, Record)) { return false; }
    if (!FGlobalTabmanager::Get()->TryInvokeTab(SpellBrowserTabName)) { return false; }
    const auto Browser = SpellBrowserWidget.Pin();
    return Browser.IsValid() && Browser->SelectSpellById(Id);
}

TSharedRef<SDockTab> FDnd5eEditorModule::SpawnSpellBrowser(const FSpawnTabArgs& Args)
{
    const auto Browser = SNew(SDnd5eSpellBrowser);

    TSharedRef<SDockTab> Tab = SNew(SDockTab).TabRole(ETabRole::NomadTab)
    [
        Browser
    ];
    SpellBrowserTab = Tab;
    SpellBrowserWidget = Browser;
    return Tab;
}

void FDnd5eEditorModule::OpenItemBrowser()
{
    FGlobalTabmanager::Get()->TryInvokeTab(ItemBrowserTabName);
}

TSharedRef<SDockTab> FDnd5eEditorModule::SpawnItemBrowser(const FSpawnTabArgs& Args)
{
    TSharedRef<SDockTab> Tab = SNew(SDockTab).TabRole(ETabRole::NomadTab)
    [
        SNew(SDnd5eItemBrowser)
    ];
    ItemBrowserTab = Tab;
    return Tab;
}

void FDnd5eEditorModule::OpenBestiaryBrowser()
{
    FGlobalTabmanager::Get()->TryInvokeTab(BestiaryBrowserTabName);
}

TSharedRef<SDockTab> FDnd5eEditorModule::SpawnBestiaryBrowser(const FSpawnTabArgs& Args)
{
    const auto Browser = SNew(SDnd5eBestiaryBrowser);
    BestiaryWidget = Browser;
    TSharedRef<SDockTab> Tab = SNew(SDockTab).TabRole(ETabRole::NomadTab)
    [
        Browser
    ];
    BestiaryBrowserTab = Tab;
    return Tab;
}

void FDnd5eEditorModule::OpenClassDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorClassDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadClassDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("ClassLoadPage","Class dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("ClassSessionUnavailable","The editor class dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorClassDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary,Settings->bLoadCharacterOptions?(Settings->OptionDatasetRoot.Path.IsEmpty()?FPaths::GetPath(Settings->DatasetRoot.Path):Settings->OptionDatasetRoot.Path):FString{});
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("ClassesLoaded","Loaded {0} class, subclass and feature records with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("ClassLoadFailure","Load failed. The active class catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenClassBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(ClassBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnClassBrowser(const FSpawnTabArgs& Args)
{
 const auto Browser=SNew(SDnd5eClassBrowser);
 LifeClassWidget=Browser;
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[Browser];
 ClassBrowserTab=Tab;
 return Tab;
}
void FDnd5eEditorModule::OpenOriginDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorOriginDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadOriginDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("OriginLoadPage","Origin dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorOriginDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("OriginSessionUnavailable","The editor origins dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorOriginDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary,Settings->bLoadCharacterOptions?(Settings->OptionDatasetRoot.Path.IsEmpty()?Settings->DatasetRoot.Path:Settings->OptionDatasetRoot.Path):FString{});
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("OriginsLoaded","Loaded {0} species and background records with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("OriginLoadFailure","Load failed. The active origin catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenOriginBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(OriginBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnOriginBrowser(const FSpawnTabArgs& Args)
{
 const auto Browser=SNew(SDnd5eOriginBrowser);
 LifeOriginWidget=Browser;
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[Browser];
 OriginBrowserTab=Tab;
 return Tab;
}
void FDnd5eEditorModule::OpenRewardDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorRewardDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadRewardDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("RewardLoadPage","Reward dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorRewardDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("RewardSessionUnavailable","The editor rewards dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorRewardDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary,
  Settings->bLoadCharacterOptions?(Settings->OptionDatasetRoot.Path.IsEmpty()?Settings->DatasetRoot.Path:Settings->OptionDatasetRoot.Path):FString{},
  Settings->bLoadFacilities?(Settings->FacilityDatasetRoot.Path.IsEmpty()?Settings->DatasetRoot.Path:Settings->FacilityDatasetRoot.Path):FString{});
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("RewardsLoaded","Loaded {0} rewards with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("RewardLoadFailure","Load failed. The active reward catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenRewardBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(RewardBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnRewardBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eRewardBrowser)];RewardBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenFacilityDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorFacilityDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadFacilityDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("FacilityLoadPage","Facility dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorFacilityDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("FacilitySessionUnavailable","The editor bastions dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorFacilityDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary,Settings->bLoadRewards?(Settings->RewardDatasetRoot.Path.IsEmpty()?Settings->DatasetRoot.Path:Settings->RewardDatasetRoot.Path):FString{});
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("BastionsLoaded","Loaded {0} facilities with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("FacilityLoadFailure","Load failed. The active facility catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenFacilityBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(FacilityBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnFacilityBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eFacilityBrowser)];FacilityBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenObjectDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorObjectDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadObjectDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("ObjectLoadPage","Object dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorObjectDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("ObjectSessionUnavailable","The editor objects dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorObjectDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("ObjectsLoaded","Loaded {0} objects with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("ObjectLoadFailure","Load failed. The active object catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenObjectBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(ObjectBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnObjectBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eObjectBrowser)];ObjectBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenDeityDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorDeityDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadDeityDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("DeityLoadPage","Deities dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorDeityDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("DeitySessionUnavailable","The editor deities dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorDeityDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bLoadRewards?Settings->DatasetRoot.Path:FString{});
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("DeitiesLoaded","Loaded {0} deities with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("DeityLoadFailure","Load failed. The active deities catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenDeityBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(DeityBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnDeityBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eDeityBrowser)];DeityBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenVariantRuleDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorVariantRuleDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadVariantRuleDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("VariantRuleLoadPage","Variant rules dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorVariantRuleDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("VariantRuleSessionUnavailable","The editor variant rules dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorVariantRuleDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,
  Settings->bLoadHazards,Settings->bLoadSharedRules,Settings->bIncludeSharedRuleSupplementary);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("VariantRulesLoaded","Loaded {0} rule definitions with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("VariantRuleLoadFailure","Load failed. The active variant rules catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenVariantRuleBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(VariantRuleBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnVariantRuleBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eVariantRuleBrowser)];VariantRuleBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenLifeReference(const FDnd5eRecordId& Target)
{
 if (Target.Category==Dnd5e::Category::Creature) { OpenEncounterCreature(Target);return; }
 if (Target.Category==Dnd5e::Category::Class)
 {
  if (!FGlobalTabmanager::Get()->TryInvokeTab(ClassBrowserTabName)) { return; }
  if (const auto Browser=LifeClassWidget.Pin()) { Browser->SelectClassById(Target); }
 }
 if (Target.Category==Dnd5e::Category::Background)
 {
  if (!FGlobalTabmanager::Get()->TryInvokeTab(OriginBrowserTabName)) { return; }
  if (const auto Browser=LifeOriginWidget.Pin()) { Browser->SelectById(Target); }
 }
}

void FDnd5eEditorModule::OpenEncounterCreature(const FDnd5eRecordId& Target)
{
 if (!FGlobalTabmanager::Get()->TryInvokeTab(BestiaryBrowserTabName)) { return; }
 if (const auto Browser=BestiaryWidget.Pin()) { Browser->OpenEncounterTarget(Target); }
}

void FDnd5eEditorModule::OpenVolumeDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorVolumeDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadVolumeDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("VolumeLoadPage","Volume dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorVolumeDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("VolumeSessionUnavailable","The editor volume dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorVolumeDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("VolumeLoaded","Loaded {0} books and adventures with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("VolumeLoadFailure","Load failed. The active volume catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenVolumeBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(VolumeBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnVolumeBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eVolumeBrowser)];VolumeBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenLifeDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorLifeDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadLifeDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("LifeLoadPage","Life dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorLifeDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("LifeSessionUnavailable","The editor life dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorLifeDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("LifeLoaded","Loaded {0} name and life records with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("LifeLoadFailure","Load failed. The active life catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenLifeBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(LifeBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnLifeBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eLifeBrowser)];LifeBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenEncounterDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorEncounterDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadEncounterDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("EncounterLoadPage","Encounter dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorEncounterDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("EncounterSessionUnavailable","The editor encounter dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorEncounterDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("EncounterLoaded","Loaded {0} encounter collections with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("EncounterLoadFailure","Load failed. The active encounter catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenEncounterBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(EncounterBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnEncounterBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eEncounterBrowser)];EncounterBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenLootDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorLootDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadLootDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("LootLoadPage","Loot dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorLootDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("LootSessionUnavailable","The editor loot dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorLootDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("LootLoaded","Loaded {0} loot with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("LootLoadFailure","Load failed. The active loot catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenLootBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(LootBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnLootBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eLootBrowser)];LootBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenTableDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorTableDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadTableDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("TableLoadPage","Tables dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorTableDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("TableSessionUnavailable","The editor tables dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorTableDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeGenerated);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("TablesLoaded","Loaded {0} tables with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("TableLoadFailure","Load failed. The active tables catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenTableBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(TableBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnTableBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eTableBrowser)];TableBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenHomecraftDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorHomecraftDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadHomecraftDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("HomecraftLoadPage","Homecrafts dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorHomecraftDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("HomecraftSessionUnavailable","The editor homecrafts dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorHomecraftDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("HomecraftsLoaded","Loaded {0} homecrafts with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("HomecraftLoadFailure","Load failed. The active homecrafts catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenHomecraftBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(HomecraftBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnHomecraftBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eHomecraftBrowser)];HomecraftBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenRecipeDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorRecipeDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadRecipeDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("RecipeLoadPage","Recipes dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorRecipeDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("RecipeSessionUnavailable","The editor recipes dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorRecipeDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("RecipesLoaded","Loaded {0} recipes with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("RecipeLoadFailure","Load failed. The active recipes catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenRecipeBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(RecipeBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnRecipeBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eRecipeBrowser)];RecipeBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenCultBoonDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorCultBoonDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadCultBoonDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("CultBoonLoadPage","Cults and boons dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorCultBoonDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("CultBoonSessionUnavailable","The editor cults and boons dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorCultBoonDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("CultsBoonsLoaded","Loaded {0} cults and boons with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("CultBoonLoadFailure","Load failed. The active cults and boons catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenCultBoonBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(CultBoonBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnCultBoonBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eCultBoonBrowser)];CultBoonBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenDeckDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorDeckDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadDeckDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("DeckLoadPage","Decks dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorDeckDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("DeckSessionUnavailable","The editor decks and cards dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorDeckDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("DecksLoaded","Loaded {0} decks and cards with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("DeckLoadFailure","Load failed. The active decks and cards catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenDeckBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(DeckBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnDeckBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eDeckBrowser)];DeckBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenVehicleDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorVehicleDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadVehicleDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("VehicleLoadPage","Vehicles dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorVehicleDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("VehicleSessionUnavailable","The editor vehicles and upgrades dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorVehicleDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("VehiclesLoaded","Loaded {0} vehicles and upgrades with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("VehicleLoadFailure","Load failed. The active vehicles and upgrades catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenVehicleBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(VehicleBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnVehicleBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eVehicleBrowser)];VehicleBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenTrapHazardDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorTrapHazardDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadTrapHazardDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("TrapHazardLoadPage","Traps and hazards dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorTrapHazardDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("TrapHazardSessionUnavailable","The editor traps and hazards dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorTrapHazardDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace,Settings->bIncludeSupplementary);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("TrapsHazardsLoaded","Loaded {0} traps and hazards with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("TrapHazardLoadFailure","Load failed. The active traps and hazards catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenTrapHazardBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(TrapHazardBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnTrapHazardBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5eTrapHazardBrowser)];TrapHazardBrowserTab=Tab;return Tab;
}
void FDnd5eEditorModule::OpenPsionicDatasetSettings()
{
 const auto* Settings=GetDefault<UDnd5eEditorPsionicDatasetSettings>();
 FModuleManager::LoadModuleChecked<ISettingsModule>(TEXT("Settings")).ShowViewer(Settings->GetContainerName(),Settings->GetCategoryName(),Settings->GetSectionName());
}
void FDnd5eEditorModule::LoadPsionicDataset()
{
 FMessageLog Log(DatasetLogName);Log.SuppressLoggingToOutputLog();Log.NewPage(LOCTEXT("PsionicLoadPage","Psionic dataset load"));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorPsionicDatasetSubsystem>():nullptr;
 if (!Session) { Log.Error(LOCTEXT("PsionicSessionUnavailable","The editor psionics dataset service is unavailable."));Log.Open(EMessageSeverity::Info,true);return; }
 auto* Settings=GetMutableDefault<UDnd5eEditorPsionicDatasetSettings>();Settings->SaveConfig();
 const auto& Result=Session->LoadSelection(Settings->DatasetRoot.Path,Settings->DatasetNamespace);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 { Log.Info(FText::Format(LOCTEXT("PsionicsLoaded","Loaded {0} psionics with {1} diagnostics."),FText::AsNumber(Result.RecordCount),FText::AsNumber(Result.Diagnostics.Num()))); }
 else { Log.Error(FText::Format(LOCTEXT("PsionicLoadFailure","Load failed. The active psionic catalog still contains {0} records."),FText::AsNumber(Session->GetRecordCount()))); }
 WriteDatasetDiagnostics(Log,Result.Diagnostics);Log.Open(EMessageSeverity::Info,true);
}
void FDnd5eEditorModule::OpenPsionicBrowser() { FGlobalTabmanager::Get()->TryInvokeTab(PsionicBrowserTabName); }
TSharedRef<SDockTab> FDnd5eEditorModule::SpawnPsionicBrowser(const FSpawnTabArgs& Args)
{
 TSharedRef<SDockTab> Tab=SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SDnd5ePsionicBrowser)];PsionicBrowserTab=Tab;return Tab;
}

IMPLEMENT_MODULE(FDnd5eEditorModule, Dnd5eEditor)

#undef LOCTEXT_NAMESPACE
