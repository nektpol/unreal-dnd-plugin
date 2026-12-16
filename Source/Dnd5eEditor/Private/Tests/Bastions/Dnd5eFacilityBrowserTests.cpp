// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Bastions/SDnd5eFacilityBrowser.h"
#include "Subsystems/Bastions/Dnd5eEditorFacilityDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eFacilityFixtures.h"
namespace Dnd5eFacilityWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eFacilityBrowserTest,"Dnd5e.Bastions.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eFacilityBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eFacilityWidgetTests;
 using namespace Dnd5eFacilityFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorFacilityDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Bastions session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 auto* RewardProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Rewards"));
 if (!Property||!RewardProperty) { return false; }
 TStrongObjectPtr<UDnd5eFacilityCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eFacilityCatalogObject>());
 TStrongObjectPtr<UDnd5eRewardCatalogObject> SavedRewards(Session->GetRewardCatalog()),Rewards(NewObject<UDnd5eRewardCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  RewardProperty->SetObjectPropertyValue_InContainer(Session,SavedRewards.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Facilities=UDnd5eJsonFacilityLibrary::BuildCatalog(Catalog.Get(),{Examples(),Extra()});
 const auto Linked=UDnd5eJsonRewardLibrary::BuildCatalog(Rewards.Get(),{Gifts()});
 if (!TestTrue(TEXT("Synthetic browser fixtures build"),Facilities.Records.Num()==3&&Linked.Records.Num()==1)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 RewardProperty->SetObjectPropertyValue_InContainer(Session,Rewards.Get());
 const auto Widget=SNew(SDnd5eFacilityBrowser);
 if (!TestTrue(TEXT("Select a special facility"),Widget->Rows.Num()==3&&Widget->SelectById(Facilities.Records[0].Header.RecordId))) { return false; }
 const auto& Overview=Widget->Pages[0];
 TestTrue(TEXT("Overview presents requirements, staffing and orders"),Contains(*Overview,TEXT("Level 5 special facility"))&&
  Contains(*Overview,TEXT("Cloud Circle"))&&Contains(*Overview,TEXT("1 (Roomy) or 2-4 (Vast)"))&&Contains(*Overview,TEXT("Research or Empower")));
 TestTrue(TEXT("Linked reward, lore and reference status"),Contains(*Widget->Pages[1],TEXT("A silver gleam."))&&
  Contains(*Widget->Pages[2],TEXT("History of the dome."))&&Contains(*Widget->Pages[4],TEXT("Source omitted")));
 TestFalse(TEXT("Gallery initially lazy"),Widget->bImagesBuilt);
 Widget->ShowPage(3);TestTrue(TEXT("Empty art explained"),Widget->bImagesBuilt&&Contains(*Widget->Pages[3],TEXT("No artwork")));
 Widget->ShowPage(5);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector snapshot survives collection"),Widget->Selection->Record.Level==5);
 TestTrue(TEXT("Basic selection replaces special details"),Widget->SelectById(Facilities.Records[1].Header.RecordId)&&
  Contains(*Overview,TEXT("Basic facility"))&&!Contains(*Overview,TEXT("Hirelings"))&&!Contains(*Widget->Pages[1],TEXT("A silver gleam."))&&!Widget->bImagesBuilt);
 RewardProperty->SetObjectPropertyValue_InContainer(Session,nullptr);
 TestTrue(TEXT("Missing catalog retains the reward name"),Widget->SelectById(Facilities.Records[0].Header.RecordId)&&
  Contains(*Widget->Pages[1],TEXT("Invented Star"))&&Contains(*Widget->Pages[1],TEXT("reward definitions not loaded")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears stale data"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
