// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Decks/SDnd5eDeckBrowser.h"
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eDeckFixtures.h"
namespace Dnd5eDeckWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeckBrowserTest,"Dnd5e.Decks.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeckBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eDeckWidgetTests;
 using namespace Dnd5eDeckFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorDeckDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Decks session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eDeckCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eDeckCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonDeckLibrary::BuildCatalog(Catalog.Get(),{Decks(),Cards(),Copy()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==6)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eDeckBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==6&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Decks come first"),Widget->Rows[0]->SortGroup==0&&Widget->Rows[2]->SortGroup==1);
 TestTrue(TEXT("Counts and replacement flags"),Contains(*Stats,TEXT("5 cards"))&&Contains(*Stats,TEXT("Replace after drawing")));
 TestTrue(TEXT("Spreads and outcomes"),Contains(*Stats,TEXT("Two paths"))&&Contains(*Stats,TEXT("Look left."))&&Contains(*Stats,TEXT("aa1")));
 TestTrue(TEXT("Reprints and source chains"),Contains(*Widget->Pages[2],TEXT("Reprinted as Small Stars")));
 TestFalse(TEXT("Lazy images"),Widget->bImagesBuilt);
 Widget->ShowPage(1);
 TestTrue(TEXT("First slot inherits the deck back"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("Deck back"))&&Contains(*Widget->Pages[1],TEXT("1 / 3")));
 Widget->ShowCard(1);
 TestTrue(TEXT("Second slot prefers its own back"),Contains(*Widget->Pages[1],TEXT("Card back"))&&Contains(*Widget->Pages[1],TEXT("2 / 3"))&&!Contains(*Widget->Pages[1],TEXT("Deck back")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Cards.Num()==3);
 TestTrue(TEXT("Card facts and reverse links"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Fire"))&&
  Contains(*Stats,TEXT("Sol"))&&Contains(*Stats,TEXT("Small Stars"))&&!Widget->bImagesBuilt);
 Widget->ShowPage(1);TestTrue(TEXT("Shared back"),Contains(*Widget->Pages[1],TEXT("Back  •  Paper Stars")));
 TestTrue(TEXT("Unlisted card remains accessible"),Widget->SelectById(Loaded.Records[2].Header.RecordId)&&Contains(*Stats,TEXT("No loaded deck lists this card.")));
 Widget->ShowPage(1);TestTrue(TEXT("No stale artwork"),Contains(*Widget->Pages[1],TEXT("No card artwork"))&&!Contains(*Widget->Pages[1],TEXT("Paper Stars")));
 TestTrue(TEXT("Art-only entry"),Widget->SelectById(Loaded.Records[3].Header.RecordId)&&Contains(*Stats,TEXT("See Images")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
