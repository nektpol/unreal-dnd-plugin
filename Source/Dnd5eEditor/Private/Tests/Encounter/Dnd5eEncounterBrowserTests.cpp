// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Encounter/SDnd5eEncounterBrowser.h"
#include "Subsystems/Encounter/Dnd5eEditorEncounterDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eEncounterFixtures.h"
namespace Dnd5eEncounterWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eEncounterBrowserTest,"Dnd5e.Encounter.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eEncounterBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eEncounterWidgetTests;
 using namespace Dnd5eEncounterFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorEncounterDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Encounter session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eEncounterCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eEncounterCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonEncounterLibrary::BuildCatalog(Catalog.Get(),{First()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==2)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 auto* Bestiary=GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>();
 if (!Bestiary) { return false; }
 auto* BestiaryProperty=FindFProperty<FObjectPropertyBase>(Bestiary->GetClass(),TEXT("Catalog"));
 if (!BestiaryProperty) { return false; }
 TStrongObjectPtr<UDnd5eCreatureCatalogObject> OldBestiary(Bestiary->GetCatalog()),NewBestiary(NewObject<UDnd5eCreatureCatalogObject>());
 ON_SCOPE_EXIT
 {
  BestiaryProperty->SetObjectPropertyValue_InContainer(Bestiary,OldBestiary.Get());
  Bestiary->OnCatalogChanged().Broadcast();
 };
 BestiaryProperty->SetObjectPropertyValue_InContainer(Bestiary,NewBestiary.Get());
 FDnd5eCreature GuardRecord;
 GuardRecord.Header.DisplayName = TEXT("Guard");
 GuardRecord.Header.RecordId.DatasetNamespace = TEXT("browser-test");
 GuardRecord.Header.RecordId.Category = Dnd5e::Category::Creature;
 GuardRecord.Header.RecordId.SourceKey = TEXT("encounter-test-guard");
 GuardRecord.Header.Provenance.AddDefaulted_GetRef().SourceId = TEXT("SYN");
 GuardRecord.HitPoints.bHasAverage = true;
 GuardRecord.HitPoints.Average = 7;
 TArray<FDnd5eDiagnostic> Messages;
 const auto Widget=SNew(SDnd5eEncounterBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==2&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Band and attitude"),Contains(*Stats,TEXT("Bridge"))&&Contains(*Stats,TEXT("Alert"))&&Contains(*Stats,TEXT("00")));
 TestTrue(TEXT("Empty Bestiary preserves target"),Contains(*Widget->Pages[2],TEXT("Unavailable in Bestiary")));
 if (!NewBestiary->GetMutableCatalog().ReplaceCreatures({GuardRecord},Messages)) { AddError(TEXT("Cannot publish test creature"));return false; }
 Bestiary->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload enables the unique matching link"),Contains(*Widget->Pages[2],TEXT("Open in Bestiary"))&&Contains(*Widget->Pages[2],TEXT("Guard")));
 FDnd5eCreature Duplicate=GuardRecord;
 Duplicate.Header.RecordId.DatasetNamespace=TEXT("another-catalog");
 if (!NewBestiary->GetMutableCatalog().ReplaceCreatures({GuardRecord,Duplicate},Messages)) { AddError(TEXT("Cannot publish ambiguous fixture"));return false; }
 Bestiary->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Ambiguity disables navigation"),Contains(*Widget->Pages[2],TEXT("Multiple matches"))&&!Contains(*Widget->Pages[2],TEXT("Open in Bestiary")));
 TestTrue(TEXT("Switch to mixed dice"),Widget->SelectById(Loaded.Records.Last().Header.RecordId)&&Contains(*Stats,TEXT("River crossing"))&&!Contains(*Stats,TEXT("Bridge")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty());
 return !HasAnyErrors();
}
#endif
