// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Objects/SDnd5eObjectBrowser.h"
#include "Subsystems/Objects/Dnd5eEditorObjectDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eObjectFixtures.h"
namespace Dnd5eObjectWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eObjectBrowserTest,"Dnd5e.Objects.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eObjectBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eObjectWidgetTests;
 using namespace Dnd5eObjectFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorObjectDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Objects session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eObjectCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eObjectCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Objects=UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements()});
 if (!TestTrue(TEXT("Browser fixture builds"),Objects.Records.Num()==3)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eObjectBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==3&&Widget->SelectById(Objects.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Readable statistics and partial abilities"),Contains(*Stats,TEXT("Tiny or Small"))&&Contains(*Stats,TEXT("Invented Ward"))&&
  Contains(*Stats,TEXT("DEX"))&&!Contains(*Stats,TEXT("Constitution"))&&Contains(*Stats,TEXT("13 (+1)"))&&Contains(*Stats,TEXT("0 ft")));
 TestTrue(TEXT("Named attacks, hits, ordinary actions and lore"),Contains(*Stats,TEXT("Flare"))&&Contains(*Stats,TEXT("Ranged Weapon Attack"))&&
  Contains(*Stats,TEXT("1d4"))&&Contains(*Stats,TEXT("Invented Signal"))&&Contains(*Stats,TEXT("An old blueprint.")));
 TestTrue(TEXT("Reprints and source chains"),Contains(*Widget->Pages[2],TEXT("Reprinted as Paper Engine"))&&Contains(*Widget->Pages[2],TEXT("/objectFluff/1")));
 TestFalse(TEXT("Lazy images"),Widget->bImagesBuilt);
 Widget->ShowPage(1);
 TestTrue(TEXT("Token and alternate credits"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("Sample artist"))&&Contains(*Widget->Pages[1],TEXT("Alternate tokens")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Actions.Num()==2);
 TestTrue(TEXT("Selecting another publication clears old data"),Widget->SelectById(Objects.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Variable defense."))&&
  Contains(*Stats,TEXT("burrow 5 ft"))&&!Contains(*Stats,TEXT("Flare"))&&!Widget->bImagesBuilt);
 Widget->ShowPage(1);TestTrue(TEXT("Empty art explained"),Contains(*Widget->Pages[1],TEXT("No artwork")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
