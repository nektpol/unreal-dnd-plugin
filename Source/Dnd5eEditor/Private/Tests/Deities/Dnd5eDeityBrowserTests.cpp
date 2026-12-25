// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Deities/SDnd5eDeityBrowser.h"
#include "Subsystems/Deities/Dnd5eEditorDeityDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eDeityFixtures.h"
namespace Dnd5eDeityWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeityBrowserTest,"Dnd5e.Deities.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeityBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eDeityWidgetTests;
 using namespace Dnd5eDeityFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorDeityDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Deities session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 auto* RewardProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Rewards"));
 if (!Property||!RewardProperty) { return false; }
 TStrongObjectPtr<UDnd5eDeityCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eDeityCatalogObject>());
 TStrongObjectPtr<UDnd5eRewardCatalogObject> SavedRewards(Session->GetRewardCatalog()),Rewards(NewObject<UDnd5eRewardCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  RewardProperty->SetObjectPropertyValue_InContainer(Session,SavedRewards.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonDeityLibrary::BuildCatalog(Catalog.Get(),{Primary(),Copies()});
 const auto Gifts=UDnd5eJsonRewardLibrary::BuildCatalog(Rewards.Get(),{Doc(TEXT(R"json({"reward":[
  {"name":"Gilded Star","source":"SYN","type":"Charm","entries":["A tiny gleam."]}]})json"),TEXT("rewards.json"))});
 if (!TestTrue(TEXT("Browser fixtures build"),Loaded.Records.Num()==5&&Gifts.Records.Num()==1)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 RewardProperty->SetObjectPropertyValue_InContainer(Session,nullptr);
 const auto Widget=SNew(SDnd5eDeityBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==5&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];const auto& Refs=Widget->Pages[2];
 TestTrue(TEXT("Facts, alignment and lore"),Contains(*Stats,TEXT("First lights"))&&Contains(*Stats,TEXT("The Lantern"))&&
  Contains(*Stats,TEXT("Neutral good"))&&Contains(*Stats,TEXT("Light, Life"))&&Contains(*Stats,TEXT("Daybreak"))&&
  Contains(*Stats,TEXT("Hilltop"))&&Contains(*Stats,TEXT("bronze"))&&Contains(*Stats,TEXT("the other")));
 TestTrue(TEXT("Related printing and optional reward notice"),Contains(*Refs,TEXT("Related printings"))&&Contains(*Refs,TEXT("Stars"))&&Contains(*Refs,TEXT("Enable Load Rewards")));
 RewardProperty->SetObjectPropertyValue_InContainer(Session,Rewards.Get());Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Piety reward preview"),Contains(*Refs,TEXT("A tiny gleam."))&&!Contains(*Refs,TEXT("Enable Load Rewards")));
 TestFalse(TEXT("Lazy artwork"),Widget->bImagesBuilt);
 Widget->ShowPage(1);
 TestTrue(TEXT("Symbol and illustration galleries"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("Holy symbol"))&&Contains(*Widget->Pages[1],TEXT("Illustrations")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector keeps detached data"),Widget->Selection->Record.Domains.Num()==2);
 TestTrue(TEXT("Same name, different pantheon"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Moon"))&&
  !Contains(*Stats,TEXT("First lights"))&&!Contains(*Refs,TEXT("A tiny gleam."))&&!Widget->bImagesBuilt);
 Widget->ShowPage(1);
 TestTrue(TEXT("No stale artwork"),Contains(*Widget->Pages[1],TEXT("No artwork supplied"))&&!Contains(*Widget->Pages[1],TEXT("Holy symbol")));
 TestTrue(TEXT("Copy and extension paths"),Widget->SelectById(Loaded.Records[4].Header.RecordId)&&Contains(*Refs,TEXT("/CopySource"))&&
  Contains(*Refs,TEXT("/ExtensionOf"))&&Contains(*Stats,TEXT("New account.")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
