// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Dnd5ePsionicFixtures.h"
#include "Browser/Psionics/SDnd5ePsionicBrowser.h"
#include "Subsystems/Psionics/Dnd5eEditorPsionicDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eTags.h"
namespace Dnd5ePsionicWidgetTests
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5ePsionicBrowserTest,"Dnd5e.Psionics.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5ePsionicBrowserTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5ePsionicWidgetTests;
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorPsionicDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Psionic session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!TestNotNull(TEXT("Session retains the reflected catalog"),Property)) { return false; }
 TStrongObjectPtr<UDnd5ePsionicCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5ePsionicCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Read=UDnd5eJsonPsionicLibrary::BuildCatalog(Catalog.Get(),{Dnd5ePsionicFixtures::Examples()});
 if (!TestTrue(TEXT("Browser fixtures build"),Read.Records.Num()==2)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Widget=SNew(SDnd5ePsionicBrowser);
 if (!TestTrue(TEXT("Discipline selection"),Widget->Rows.Num()==2&&Widget->SelectById(Read.Records[0].Header.RecordId))) { return false; }
 TestTrue(TEXT("Order, focus, concentration and psi range"),Contains(*Widget->Pages[0],TEXT("Echo discipline"))&&
  Contains(*Widget->Pages[0],TEXT("Psychic Focus"))&&Contains(*Widget->Pages[0],TEXT("Quiet Bell (1-4 psi, concentration, 2 rounds)")));
 TestTrue(TEXT("Submode names and text"),Contains(*Widget->Pages[0],TEXT("Near Echo (2 psi)"))&&
  Contains(*Widget->Pages[0],TEXT("Far Echo (3 psi)"))&&Contains(*Widget->Pages[0],TEXT("Listen carefully.")));
 Widget->ShowPage(1);
 TestTrue(TEXT("Located references"),Contains(*Widget->Pages[1],TEXT("/Modes/1/Submodes/0/Description/0/"))&&
  Contains(*Widget->Pages[1],TEXT("Source omitted")));
 Widget->ShowPage(2);CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Inspector snapshot survives collection"),Widget->Selection->Record.Kind==EDnd5ePsionicKind::Discipline);
 TestTrue(TEXT("Switching to a talent clears discipline fields"),Widget->SelectById(Read.Records[1].Header.RecordId)&&
  Contains(*Widget->Pages[0],TEXT("Psionic talent"))&&Contains(*Widget->Pages[0],TEXT("A small signal."))&&
  !Contains(*Widget->Pages[0],TEXT("Psychic Focus"))&&!Contains(*Widget->Pages[0],TEXT("Near Echo")));
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears the old selection"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty()&&
  !Contains(*Widget->Pages[0],TEXT("A small signal.")));
 return !HasAnyErrors();
}
#endif
