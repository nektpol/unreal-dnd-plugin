// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Tables/SDnd5eTableBrowser.h"
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eTableFixtures.h"
namespace Dnd5eTableWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTableBrowserTest,"Dnd5e.Tables.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTableBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eTableWidgetTests;
 using namespace Dnd5eTableFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorTableDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Tables session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eTableCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eTableCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonTableLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==4)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eTableBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==4&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Standalone grid"),Contains(*Stats,TEXT("Winds"))&&Contains(*Stats,TEXT("Weather"))&&Contains(*Stats,TEXT("Clear sky East Light Clouds"))&&Contains(*Stats,TEXT("Morning only.")));
 TestTrue(TEXT("Linked publications"),Contains(*Widget->Pages[2],TEXT("South"))&&Contains(*Widget->Pages[2],TEXT("North")));
 Widget->ShowPage(1);
 TestTrue(TEXT("No cell artwork"),Widget->bImagesBuilt&&Contains(*Widget->Pages[1],TEXT("No illustrations")));
 Widget->ShowPage(3);
 CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.Tables.Num()==1);
 TestTrue(TEXT("Switch selects group"),Widget->SelectById(Loaded.Records.Last().Header.RecordId)&&Contains(*Stats,TEXT("Table 1 of 2"))&&
  Contains(*Stats,TEXT("West trail"))&&Contains(*Stats,TEXT("Light breeze"))&&Contains(*Stats,TEXT("Rising wind"))&&!Contains(*Stats,TEXT("Clear sky East Light Clouds")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
