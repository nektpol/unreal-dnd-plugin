// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Life/SDnd5eLifeBrowser.h"
#include "Subsystems/Life/Dnd5eEditorLifeDatasetSubsystem.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eLifeFixtures.h"
namespace Dnd5eLifeWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLifeBrowserTest,"Dnd5e.Life.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eLifeBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eLifeWidgetTests;
 using namespace Dnd5eLifeFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorLifeDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Life session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eLifeCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eLifeCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonLifeLibrary::BuildCatalog(Catalog.Get(),{First(),History()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Records.Num()==4)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eLifeBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==4&&Widget->SelectById(Loaded.Records[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Name options and percentile zero"),Contains(*Stats,TEXT("Valley"))&&Contains(*Stats,TEXT("Aster"))&&Contains(*Stats,TEXT("00"))&&Contains(*Stats,TEXT("Estuary")));
 TestTrue(TEXT("Class history and extra headings"),Widget->SelectById(Loaded.Records[1].Header.RecordId)&&Contains(*Stats,TEXT("Practice daily"))&&!Contains(*Stats,TEXT("Aster")));
 TestTrue(TEXT("Background reasons"),Widget->SelectById(Loaded.Records[2].Header.RecordId)&&Contains(*Stats,TEXT("Letters"))&&!Contains(*Stats,TEXT("Practice daily")));
 TestTrue(TEXT("Trinkets"),Widget->SelectById(Loaded.Records.Last().Header.RecordId)&&Contains(*Stats,TEXT("Wooden compass")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty());
 return !HasAnyErrors();
}
#endif
