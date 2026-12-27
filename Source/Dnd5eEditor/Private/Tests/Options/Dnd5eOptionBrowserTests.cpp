#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Classes/SDnd5eClassBrowser.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eTags.h"
namespace
{
 bool Contains(SWidget& W,const FString& Text)
 {
  if (W.GetTypeAsString()==TEXT("STextBlock")&&static_cast<STextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  if (W.GetTypeAsString()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(W).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=W.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (Contains(*Children->GetChildAt(I),Text)) { return true; } }return false;
 }
 FDnd5eJsonDocument Document(const FString& Text) { FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("option-widget");D.Context.RelativeFilePath=TEXT("fixture.json");D.JsonText=Text;return D; }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOptionBrowserTest,"Dnd5e.Options.Editor.SelectionAndRefresh",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOptionBrowserTest::RunTest(const FString& Parameters)
{
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>():nullptr;if (!TestNotNull(TEXT("Class editor session exists"),Session)) { return false; }
 auto* ClassProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));auto* OptionProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Options"));
 const TStrongObjectPtr<UDnd5eClassCatalogObject> Original(Session->GetCatalog()),ClassCatalog(NewObject<UDnd5eClassCatalogObject>());const TStrongObjectPtr<UDnd5eOptionCatalogObject> OriginalOptions(Session->GetOptionCatalog()),Options(NewObject<UDnd5eOptionCatalogObject>());
 ON_SCOPE_EXIT { ClassProperty->SetObjectPropertyValue_InContainer(Session,Original.Get());OptionProperty->SetObjectPropertyValue_InContainer(Session,OriginalOptions.Get());Session->OnCatalogChanged().Broadcast(); };
 auto Classes=UDnd5eJsonClassLibrary::BuildCatalog(ClassCatalog.Get(),{Document(TEXT(R"json({"class":[{"name":"Invented Adept","source":"SYN","entries":["Choose {@feat Invented Gift|SYN}."],"optionalfeatureProgression":[{"name":"Techniques","featureType":["EI"],"progression":{"2":1}}]}]})json"))});
 auto Read=UDnd5eJsonOptionLibrary::BuildCatalog(Options.Get(),{Document(TEXT(R"json({"feat":[{"name":"Invented Gift","source":"SYN","category":"G","prerequisite":[{"level":4}],"ability":[{"wis":1}],"entries":["A gift from careful practice."]}],"optionalfeature":[{"name":"Invented Technique","source":"SYN","featureType":["EI"],"entries":["Technique body."]}],"charoption":[{"name":"Invented Secret","source":"SYN","optionType":["CS"],"prerequisite":[{"level":2,"note":"Read the clue."}],"entries":["Find the clue."],"reprintedAs":[{"tag":"background","uid":"New Secret|NEXT"}]}],"charoptionFluff":[{"name":"Invented Secret","source":"SYN","images":[{"type":"image","href":{"type":"internal","path":"sample.png"}}]}],"featFluff":[{"name":"Invented Gift","source":"SYN","entries":["Gift lore."]}]})json"))});
 if (!TestTrue(TEXT("Widget fixtures build"),Classes.Status==EDnd5eJsonReadStatus::Success&&Read.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 ClassProperty->SetObjectPropertyValue_InContainer(Session,ClassCatalog.Get());OptionProperty->SetObjectPropertyValue_InContainer(Session,Options.Get());const auto Widget=SNew(SDnd5eClassBrowser);
 TestEqual(TEXT("All imported definitions are selectable"),Widget->OptionRows.Num(),3);TestTrue(TEXT("Class overview stays intact"),Widget->Model.HasClass());
 TestTrue(TEXT("Progression definitions are available in grants"),Contains(*Widget->Pages[SDnd5eClassBrowser::EPage::Grants],TEXT("matching definitions")));
 const auto* Gift=Read.Records.FindByPredicate([](const auto& R){return R.Header.DisplayName==TEXT("Invented Gift");});if (!TestNotNull(TEXT("Gift fixture exists"),Gift)) { return false; }
 Widget->SetCreationOnly(true);
 TestTrue(TEXT("Dedicated selection shows the creation category"),Widget->OptionRows.Num()==1&&Widget->OptionRows[0]->Label.Contains(TEXT("Character Secret"))&&Widget->Selection->Option.Identity.Category==Dnd5e::Category::CharacterOption);
 TestTrue(TEXT("Creation detail includes type, note, prose and cross-category reprint"),Contains(*Widget->OptionBody,TEXT("Character Secret"))&&Contains(*Widget->OptionBody,TEXT("Read the clue."))&&Contains(*Widget->OptionBody,TEXT("Find the clue."))&&Contains(*Widget->OptionBody,TEXT("New Secret | NEXT")));
 TestTrue(TEXT("Image-only supplement is available without a blank lore section"),Widget->SelectedArtwork.Num()==1&&Contains(*Widget->OptionBody,TEXT("View artwork"))&&!Contains(*Widget->OptionBody,TEXT("Lore")));
 TestTrue(TEXT("Exact option ID opens Options & feats"),Widget->SelectOptionById(Gift->Header.RecordId)&&Widget->GetActivePage()==SDnd5eClassBrowser::EPage::Options);
 TestTrue(TEXT("A feat link restores all options and clears the previous image"),!Widget->bCreationOnly&&Widget->OptionRows.Num()==3&&Widget->SelectedArtwork.IsEmpty());
 TestTrue(TEXT("Option body includes prerequisites, prose, grants and attached lore"),Contains(*Widget->OptionBody,TEXT("Level 4+"))&&Contains(*Widget->OptionBody,TEXT("careful practice"))&&Contains(*Widget->OptionBody,TEXT("Wisdom +1"))&&Contains(*Widget->OptionBody,TEXT("Gift lore")));
 TestEqual(TEXT("Typed option snapshot is attached"),Widget->Selection->Option.Header.DisplayName,FString(TEXT("Invented Gift")));const TWeakObjectPtr<UDnd5eClassBrowserSelection> Weak(Widget->Selection.Get());CollectGarbage(RF_NoFlags);TestTrue(TEXT("Inspector owns option snapshot through GC"),Weak.IsValid());
 auto Copy=Widget->Selection->Option;Copy.Header.DisplayName=TEXT("Altered");FDnd5eCharacterOption Unchanged;Options->TryGetRecord(Gift->Header.RecordId,Unchanged);TestEqual(TEXT("Read-only copy does not alter catalog"),Unchanged.Header.DisplayName,FString(TEXT("Invented Gift")));
 TArray<FDnd5eDiagnostic> Issues;Options->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();TestTrue(TEXT("Reload removing options clears stale inspector and list"),Widget->Selection->Option.Header.DisplayName.IsEmpty()&&Widget->OptionRows.IsEmpty());
 return !HasAnyErrors();
}
#endif
