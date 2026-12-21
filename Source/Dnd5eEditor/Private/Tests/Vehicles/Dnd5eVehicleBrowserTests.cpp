// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Vehicles/SDnd5eVehicleBrowser.h"
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eVehicleFixtures.h"
namespace Dnd5eVehicleWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVehicleBrowserTest,"Dnd5e.Vehicles.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVehicleBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVehicleWidgetTests;
 using namespace Dnd5eVehicleFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorVehicleDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Vehicles session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eVehicleCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eVehicleCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==4)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eVehicleBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==4&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Part headings, cost notes, actions and lore"),Contains(*Stats,TEXT("Ink jet"))&&Contains(*Stats,TEXT("included"))&&
  Contains(*Stats,TEXT("Magical Attack:"))&&Contains(*Stats,TEXT("Steer"))&&Contains(*Stats,TEXT("Pull"))&&Contains(*Stats,TEXT("Kite lore"))&&Contains(*Stats,TEXT("50 gp"))&&
  Contains(*Stats,TEXT("2 actions"))&&Contains(*Stats,TEXT("mph")));
 TestTrue(TEXT("Reprints and source chains"),Contains(*Widget->Pages[2],TEXT("Reprinted as Paper Kite"))&&Contains(*Widget->Pages[2],TEXT("/vehicleFluff/0")));
 TestFalse(TEXT("Lazy images"),Widget->bImagesBuilt);
 Widget->ShowPage(1);
 TestTrue(TEXT("Empty art explained"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("No artwork")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Components.Num()==4);
 TestTrue(TEXT("Other publication clears old data"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("21 (19 while motionless)"))&&
  !Contains(*Stats,TEXT("Ink jet"))&&!Widget->bImagesBuilt);
 Widget->ShowPage(1);TestTrue(TEXT("Declared but absent art"),Contains(*Widget->Pages[1],TEXT("Include supplementary")));
 TestTrue(TEXT("Creature formula"),Widget->SelectById(Loaded.Records[2].Header.RecordId)&&Contains(*Stats,TEXT("1d8 + 1"))&&Contains(*Stats,TEXT("gear")));
 TestTrue(TEXT("Upgrade and citation"),Widget->SelectById(Loaded.Records[3].Header.RecordId)&&Contains(*Stats,TEXT("Reinforced paper"))&&
  Contains(*Stats,TEXT("Ship Hull"))&&!Contains(*Stats,TEXT("Kite lore"))&&Contains(*Widget->Pages[2],TEXT("OTHER p. 7")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
