// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Homecrafts/SDnd5eHomecraftBrowser.h"
#include "Subsystems/Homecrafts/Dnd5eEditorHomecraftDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eHomecraftFixtures.h"
namespace Dnd5eHomecraftWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eHomecraftBrowserTest,"Dnd5e.Homecrafts.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eHomecraftBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eHomecraftWidgetTests;
 using namespace Dnd5eHomecraftFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorHomecraftDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Homecrafts session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eHomecraftCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eHomecraftCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonHomecraftLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==2)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eHomecraftBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==2&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Sizing and designers"),Contains(*Stats,TEXT("13 cm"))&&Contains(*Stats,TEXT("Example maker"))&&Contains(*Stats,TEXT("Intermediate")));
 TestTrue(TEXT("Materials and steps"),Contains(*Stats,TEXT("3.75 mm"))&&Contains(*Stats,TEXT("White wool"))&&Contains(*Stats,TEXT("Panel")));
 TestTrue(TEXT("Background and related records"),Contains(*Stats,TEXT("Sky story."))&&Contains(*Stats,TEXT("Extra detail"))&&Contains(*Widget->Pages[2],TEXT("Mist")));
 Widget->ShowPage(1);
 TestTrue(TEXT("Artwork empty state"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("No illustrations")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Hooks.Num()==1);
 TestTrue(TEXT("Switch clears previous details"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Fasten off."))&&!Contains(*Stats,TEXT("Buttons")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
