// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/VariantRules/SDnd5eVariantRuleBrowser.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eVariantRuleFixtures.h"
namespace Dnd5eVariantRuleWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVariantRuleBrowserTest,"Dnd5e.VariantRules.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVariantRuleBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVariantRuleWidgetTests;
 using namespace Dnd5eVariantRuleFixtures;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorVariantRuleDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Variant rules session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!Property) { return false; }
 TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eRuleDefinitionCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonRuleDefinitionLibrary::BuildCatalog(Catalog.Get(),{Rules()});
 if (!TestTrue(TEXT("Browser fixture builds"),Loaded.Definitions.Num()==3)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5eVariantRuleBrowser);
 if (!TestTrue(TEXT("Initial selection"),Widget->Rows.Num()==3&&Widget->SelectById(Loaded.Definitions[0].Header.RecordId))) { return false; }
 const auto& Stats=Widget->Pages[0];
 TestTrue(TEXT("Rule type, entries and internal link"),Contains(*Stats,TEXT("Variant Optional"))&&Contains(*Stats,TEXT("Travel"))&&Contains(*Stats,TEXT("mapper")));
 TestTrue(TEXT("Nested table with footnote"),Contains(*Stats,TEXT("Stars"))&&Contains(*Stats,TEXT("Before dawn.")));
 TestTrue(TEXT("Links, hazard and other source"),Contains(*Widget->Pages[2],TEXT("Reprinted as Star chart"))&&
  Contains(*Widget->Pages[2],TEXT("Reprinted as hazard"))&&Contains(*Widget->Pages[2],TEXT("OTHER p. 14")));
 TestFalse(TEXT("No eager decode"),Widget->bImagesBuilt);
 Widget->ShowPage(1);TestTrue(TEXT("Gallery on demand"),Widget->bImagesBuilt&&!Contains(*Widget->Pages[1],TEXT("No illustrations")));
 Widget->ShowPage(3);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector retains a detached record"),Widget->Selection->Record.ReprintSelectors.Num()==2);
 TestTrue(TEXT("Later printing"),Widget->SelectById(Loaded.Definitions[1].Header.RecordId)&&Contains(*Stats,TEXT("Core rule"))&&
  Contains(*Stats,TEXT("Choose a bearing."))&&!Contains(*Stats,TEXT("Travel"))&&!Widget->bImagesBuilt);
 TestTrue(TEXT("Earlier printing"),Contains(*Widget->Pages[2],TEXT("Earlier printings"))&&Contains(*Widget->Pages[2],TEXT("SYN p. 6")));
 Widget->ShowPage(1);TestTrue(TEXT("No stale artwork"),Contains(*Widget->Pages[1],TEXT("No illustrations")));
 TestTrue(TEXT("Unloaded reprint explained"),Widget->SelectById(Loaded.Definitions[2].Header.RecordId)&&Contains(*Widget->Pages[2],TEXT("Reprint unavailable")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceDefinitions({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&!Widget->bImagesBuilt);
 return !HasAnyErrors();
}
#endif
