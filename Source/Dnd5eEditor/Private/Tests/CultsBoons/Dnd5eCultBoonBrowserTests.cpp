// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/CultsBoons/SDnd5eCultBoonBrowser.h"
#include "Subsystems/CultsBoons/Dnd5eEditorCultBoonDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eCultBoonFixtures.h"
namespace Dnd5eCultBoonWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCultBoonBrowserTest,"Dnd5e.CultsBoons.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCultBoonBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eCultBoonWidgetTests;
 using namespace Dnd5eCultBoonFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorCultBoonDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Cults and boons session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eCultBoonCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eCultBoonCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==3)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eCultBoonBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==3&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Cults come first"),Widget->Rows[0]->SortGroup==0&&Widget->Rows[1]->SortGroup==0&&Widget->Rows[2]->SortGroup==1);
 TestTrue(TEXT("Classification and cult fields"),Contains(*Stats,TEXT("Solar"))&&Contains(*Stats,TEXT("Goal"))&&Contains(*Stats,TEXT("lost"))&&Contains(*Stats,TEXT("Keepers")));
 TestTrue(TEXT("Signature spells and structured rites"),Contains(*Stats,TEXT("Glimmer"))&&Contains(*Stats,TEXT("1st level"))&&Contains(*Stats,TEXT("Rites")));
 TestTrue(TEXT("Reprints and additional sources"),Contains(*Widget->Pages[2],TEXT("Reprinted as New Circle"))&&Contains(*Widget->Pages[2],TEXT("OTHER p. 17")));
 TestFalse(TEXT("No empty artwork tab"),Contains(*Widget,TEXT("Images")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Reprints.Num()==1);
 TestTrue(TEXT("Boon replaces cult at same name and source"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Ability score adjustment"))&&
  Contains(*Stats,TEXT("equal penalty"))&&Contains(*Stats,TEXT("Ray"))&&!Contains(*Stats,TEXT("Goal")));
 TestTrue(TEXT("Later edition without signature spells"),Widget->SelectById(Loaded.Records[2].Header.RecordId)&&Contains(*Stats,TEXT("Another edition."))&&!Contains(*Stats,TEXT("Signature spells")));
 TestTrue(TEXT("Both earlier records are reachable"),Contains(*Widget->Pages[2],TEXT("Earlier printings"))&&Contains(*Widget->Pages[2],TEXT("SYN p. 5"))&&Contains(*Widget->Pages[2],TEXT("SYN p. 6")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
