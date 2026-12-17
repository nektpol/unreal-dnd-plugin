// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/TrapsHazards/SDnd5eTrapHazardBrowser.h"
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eTrapHazardFixtures.h"
namespace Dnd5eTrapHazardWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTrapHazardBrowserTest,"Dnd5e.TrapsHazards.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTrapHazardBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eTrapHazardWidgetTests;
 using namespace Dnd5eTrapHazardFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorTrapHazardDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Traps and hazards session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eTrapHazardCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eTrapHazardCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==4)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eTrapHazardBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==4&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Complex trap sections"),Contains(*Stats,TEXT("Complex trap"))&&Contains(*Stats,TEXT("Deadly"))&&
  Contains(*Stats,TEXT("Nuisance"))&&Contains(*Stats,TEXT("Counts 20 and 10"))&&Contains(*Stats,TEXT("Fold the page"))&&
  Contains(*Stats,TEXT("1d4"))&&Contains(*Stats,TEXT("Ink leaks"))&&Contains(*Stats,TEXT("Invented Guard"))&&Contains(*Stats,TEXT("Trap lore")));
 TestTrue(TEXT("Reprints and source chains"),Contains(*Widget->Pages[2],TEXT("Reprinted as Paper Coil"))&&Contains(*Widget->Pages[2],TEXT("/trapFluff/0")));
 TestFalse(TEXT("Lazy images"),Widget->bImagesBuilt);
 Widget->ShowPage(1);
 TestTrue(TEXT("Empty art explained"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("No artwork")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Ratings.Num()==2);
 TestTrue(TEXT("Other publication clears old data"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Until"))&&
  !Contains(*Stats,TEXT("Constant elements"))&&!Widget->bImagesBuilt);
 Widget->ShowPage(1);TestTrue(TEXT("Declared but absent art"),Contains(*Widget->Pages[1],TEXT("Artwork declared")));
 TestTrue(TEXT("Explicit zero bonus"),Widget->SelectById(Loaded.Records[2].Header.RecordId)&&Contains(*Stats,TEXT("Haunt bonus +0"))&&
  Contains(*Stats,TEXT("10 or higher")));
 TestTrue(TEXT("Hazard lore and citation"),Widget->SelectById(Loaded.Records[3].Header.RecordId)&&Contains(*Stats,TEXT("Hazard lore"))&&
  !Contains(*Stats,TEXT("Trap lore"))&&Contains(*Widget->Pages[2],TEXT("OTHER p. 7")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
