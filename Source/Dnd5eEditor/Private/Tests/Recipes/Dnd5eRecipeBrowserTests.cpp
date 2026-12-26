// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Recipes/SDnd5eRecipeBrowser.h"
#include "Subsystems/Recipes/Dnd5eEditorRecipeDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eRecipeFixtures.h"
namespace Dnd5eRecipeWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRecipeBrowserTest,"Dnd5e.Recipes.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRecipeBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eRecipeWidgetTests;
 using namespace Dnd5eRecipeFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorRecipeDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Recipes session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eRecipeCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eRecipeCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonRecipeLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==2)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eRecipeBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==2&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Diet, serving range and numeric yield"),Contains(*Stats,TEXT("Vegan"))&&Contains(*Stats,TEXT("2\u20134 with tea"))&&Contains(*Stats,TEXT("Makes</>  6")));
 TestTrue(TEXT("Ingredient groups and quantities"),Contains(*Stats,TEXT("Batter"))&&Contains(*Stats,TEXT("1\u00bd cups of meal and 2 pears"))&&Contains(*Stats,TEXT("One-half cup")));
 TestTrue(TEXT("Equipment and steps"),Contains(*Stats,TEXT("One pan"))&&Contains(*Stats,TEXT("Fold gently."))&&Contains(*Stats,TEXT("Finish")));
 TestTrue(TEXT("Cook notes and copied background"),Contains(*Stats,TEXT("warm"))&&Contains(*Stats,TEXT("Festival fare."))&&Contains(*Stats,TEXT("flipping one")));
 TestTrue(TEXT("Linked recipe"),Contains(*Widget->Pages[2],TEXT("Red drizzle")));
 Widget->ShowPage(1);
 TestTrue(TEXT("Artwork empty state"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("No illustrations")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Ingredients.Num()==3);
 TestTrue(TEXT("Switch clears previous details"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Mix."))&&!Contains(*Stats,TEXT("Equipment")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
