// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Loot/SDnd5eLootBrowser.h"
#include "Subsystems/Loot/Dnd5eEditorLootDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eLootFixtures.h"
namespace Dnd5eLootWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLootBrowserTest,"Dnd5e.Loot.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eLootBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eLootWidgetTests;
 using namespace Dnd5eLootFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorLootDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Loot session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eLootCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eLootCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonLootLibrary::BuildCatalog(Catalog.Get(),{First()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==4)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eLootBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==4&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Individual currency"),Contains(*Stats,TEXT("2d6*10")));
 TestTrue(TEXT("Switch to magic items"),Widget->SelectById(Loaded.Records.Last().Header.RecordId)&&Contains(*Stats,TEXT("Second"))&&
  Contains(*Stats,TEXT("Thing"))&&!Contains(*Stats,TEXT("2d6*10")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty());
 return !HasAnyErrors();
}
#endif
