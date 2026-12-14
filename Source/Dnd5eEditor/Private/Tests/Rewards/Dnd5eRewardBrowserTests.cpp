// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Rewards/SDnd5eRewardBrowser.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eTags.h"
namespace Dnd5eRewardWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
 FDnd5eJsonDocument Document(const FString& Text) { FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("reward-widget");D.Context.RelativeFilePath=TEXT("fixture.json");D.JsonText=Text;return D; }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRewardBrowserTest,"Dnd5e.Rewards.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRewardBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eRewardWidgetTests;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorRewardDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Reward session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 auto* OptionProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Options"));
 if (!Property||!OptionProperty) { return false; }
 TStrongObjectPtr<UDnd5eRewardCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eRewardCatalogObject>());
 TStrongObjectPtr<UDnd5eOptionCatalogObject> SavedOptions(Session->GetOptionCatalog()),Options(NewObject<UDnd5eOptionCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  OptionProperty->SetObjectPropertyValue_InContainer(Session,SavedOptions.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Rewards=UDnd5eJsonRewardLibrary::BuildCatalog(Catalog.Get(),{Document(TEXT(R"json({
  "reward":[{"name":"Sample Echo","source":"SYN","type":"Charm","rarity":"rare","entries":["An invented story."],
    "seeAlsoFacility":["invented hall|SYN"],"reprintedAs":[{"tag":"feat","uid":"New Gift|NEXT"}],
    "additionalSpells":[{"resourceName":"Glimmers","innate":{"_":{"limited":{"1":["invented song"]}}}}]}],
  "rewardFluff":[{"name":"Sample Echo","source":"SYN","entries":["Invented lore."]}]
 })json"))});
 const auto Feats=UDnd5eJsonOptionLibrary::BuildCatalog(Options.Get(),{Document(TEXT(R"json({"feat":[{"name":"New Gift","source":"NEXT","entries":["New details."]}]})json"))});
 if (!TestTrue(TEXT("Synthetic browser fixtures build"),Rewards.Records.Num()==1&&Feats.Records.Num()==1)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 OptionProperty->SetObjectPropertyValue_InContainer(Session,Options.Get());
 const auto Widget=SNew(SDnd5eRewardBrowser);
 TestTrue(TEXT("Selection displays text, facility and feat"),Widget->Rows.Num()==1&&Widget->SelectById(Rewards.Records[0].Header.RecordId)&&
  Contains(*Widget->Pages[0],TEXT("invented story"))&&Contains(*Widget->Pages[0],TEXT("invented hall"))&&Contains(*Widget->Pages[0],TEXT("New Gift")));
 TestTrue(TEXT("Spell grants and lore readable"),Contains(*Widget->Pages[1],TEXT("invented song"))&&Contains(*Widget->Pages[1],TEXT("Glimmers"))&&Contains(*Widget->Pages[2],TEXT("Invented lore")));
 TestTrue(TEXT("Reference inventory includes located facility"),Contains(*Widget->Pages[4],TEXT("/Facilities/0")));
 TestFalse(TEXT("Gallery initially lazy"),Widget->bImagesBuilt);
 Widget->ShowPage(3);TestTrue(TEXT("Empty art explained"),Widget->bImagesBuilt&&Contains(*Widget->Pages[3],TEXT("No artwork")));
 Widget->ShowPage(5);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector snapshot survives collection"),Widget->Selection->Record.RewardType==TEXT("Charm"));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears stale data"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
