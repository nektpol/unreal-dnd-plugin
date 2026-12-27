// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Browser/Classes/SDnd5eClassBrowser.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Settings/Classes/Dnd5eEditorClassDatasetSettings.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/IToolTip.h"
#include "Widgets/SWindow.h"
#include "ToolMenus.h"
#include "ToolMenu.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/SBoxPanel.h"

namespace
{
 FDnd5eJsonDocument Primary()
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("browser-test");D.Context.RelativeFilePath=TEXT("classes.json");
  D.JsonText=TEXT(R"json({"class":[
   {"name":"Invented Adept","source":"SYN-14","edition":"classic","hd":{"number":1,"faces":8},"proficiency":["int","wis"],"primaryAbility":[{"str":true},{"dex":true}],
    "classFeatures":["Training|Invented Adept|SYN-14|1|SYN-14",
     {"classFeature":"Further Training|Invented Adept|SYN-14|2|SYN-14","gainSubclassFeature":true},
     "After Training|Invented Adept|SYN-14|2|SYN-14"],
    "classTableGroups":[{"title":"Focus","colLabels":["{@tip Points|Focus points available}"],"rows":[[1],[2]]},{"title":"Spell Slots","colLabels":["1st","2nd"],"rowsSpellProgression":[[2,0],[3,0]]}],"cantripProgression":[1,2],
    "startingProficiencies":{"tools":["An instrument or artisan tool"],"toolProficiencies":[{"anyMusicalInstrument":1},{"anyArtisansTool":1}]},
    "multiclassing":{"requirements":{"str":13,"or":[{"dex":13,"wis":13}]},"proficienciesGained":{"skills":[{"any":1}]}},
    "startingEquipment":{"additionalFromBackground":true,"defaultData":[{"A":[{"item":"Invented Blade|SYN","quantity":2},{"value":500}],"B":[{"special":"An authored book"}]}]},
    "additionalSpells":[{"name":"Shared gift","ability":"int","known":{"1":{"daily":{"1":["Spark|SYN","Ward|SYN"],"1e":["Glow|SYN"]}}},"expanded":{"s2":[{"choose":"level=2|class=Wizard"}]}}],
    "featProgression":[{"name":"An invented choice","category":["SYN"],"progression":{"2":1}}],"otherSources":[{"source":"ALT","page":7}]},
   {"name":"Invented Adept","source":"SYN-24","edition":"one","classFeatures":["Revised Training|Invented Adept|SYN-24|1|SYN-24"]},
   {"name":"Other Class","source":"SYN-14"}],
   "subclass":[{"name":"Invented Path","shortName":"Path","source":"SYN-PATH","className":"Invented Adept","classSource":"SYN-14","subclassFeatures":["Path Gift|Invented Adept|SYN-14|Path|SYN-PATH|2|SYN-PATH"],"subclassTableGroups":[{"colLabels":["Gift count"],"rows":[[0],[1]]}]},
    {"name":"Second Path","shortName":"Second","source":"SYN-14","className":"Invented Adept","classSource":"SYN-14","subclassFeatures":["Second Gift|Invented Adept|SYN-14|Second|SYN-14|2|SYN-14"]},
    {"name":"Revised Path","shortName":"Path","source":"SYN-PATH24","className":"Invented Adept","classSource":"SYN-24","subclassFeatures":["Revised Gift|Invented Adept|SYN-24|Path|SYN-PATH24|3|SYN-PATH24"]}],
   "classFeature":[{"name":"Training","source":"SYN-14","className":"Invented Adept","classSource":"SYN-14","level":1,"entries":["{@b Training details.}",{"type":"options","count":1,"entries":[{"type":"refClassFeature","classFeature":"Further Training|Invented Adept|SYN-14|2|SYN-14"}]}]},
    {"name":"Further Training","source":"SYN-14","className":"Invented Adept","classSource":"SYN-14","level":2,"entries":["Further training details."],"consumes":{"name":"Focus","amount":1}},
    {"name":"After Training","source":"SYN-14","className":"Invented Adept","classSource":"SYN-14","level":2,"entries":["After the subclass training."]},
    {"name":"Revised Training","source":"SYN-24","className":"Invented Adept","classSource":"SYN-24","level":1,"entries":["Revised training details."]},
    {"name":"Unlinked Secret","source":"SYN-14","className":"Invented Adept","classSource":"SYN-14","level":3,"entries":["Do not invent a feature gain from an orphan record."]}],
   "subclassFeature":[{"name":"Path Gift","source":"SYN-PATH","className":"Invented Adept","classSource":"SYN-14","subclassShortName":"Path","subclassSource":"SYN-PATH","level":2,"entries":["Legacy path gift."]},
    {"name":"Second Gift","source":"SYN-14","className":"Invented Adept","classSource":"SYN-14","subclassShortName":"Second","subclassSource":"SYN-14","level":2,"entries":["Second path gift."]},
    {"name":"Revised Gift","source":"SYN-PATH24","className":"Invented Adept","classSource":"SYN-24","subclassShortName":"Path","subclassSource":"SYN-PATH24","level":3,"entries":["Revised path gift."]}]})json");return D;
 }
 FDnd5eJsonDocument Lore()
 {
  auto D=Primary();D.Context.RelativeFilePath=TEXT("fluff.json");D.JsonText=TEXT(R"({"classFluff":[{"name":"Invented Adept","source":"SYN-14","entries":["{@i Adept lore.}"]}],"subclassFluff":[{"name":"Invented Path","shortName":"Path","source":"SYN-PATH","className":"Invented Adept","classSource":"SYN-14","entries":["Path lore."]}]})");return D;
 }
 FDnd5eRecordId Id(const FDnd5eJsonClassReadResult& R,FGameplayTag Category,const TCHAR* Source,const TCHAR* Name=nullptr)
 { const auto* Found=R.Records.FindByPredicate([&](const auto& X){return X.Header.RecordId.Category==Category&&X.Identity.SourceId==Source&&(!Name||X.Header.DisplayName==Name);});return Found?Found->Header.RecordId:FDnd5eRecordId{}; }
 bool HasText(SWidget& Widget,const TCHAR* Text)
 {
  if (Widget.GetType()==TEXT("STextBlock")&&static_cast<STextBlock&>(Widget).GetText().ToString().Contains(Text)) { return true; }
  if (Widget.GetType()==TEXT("SRichTextBlock")&&static_cast<SRichTextBlock&>(Widget).GetText().ToString().Contains(Text)) { return true; }
  auto* Children=Widget.GetChildren();for (int32 I=0;I<Children->Num();++I) { if (HasText(*Children->GetChildAt(I),Text)) { return true; } } return false;
 }
 TSharedPtr<SButton> FindReferenceLink(const TSharedRef<SWidget>& Root, const TCHAR* Label)
 {
  if (Root->GetTag() == FName(TEXT("Dnd5eClassReference")) && HasText(*Root, Label))
  {
   return StaticCastSharedRef<SButton>(Root);
  }
  auto* Children = Root->GetChildren();
  for (int32 Index = 0; Index < Children->Num(); ++Index)
  {
   if (auto Link = FindReferenceLink(Children->GetChildAt(Index), Label)) { return Link; }
  }
  return nullptr;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassBrowserModelTest,"Dnd5e.Classes.Editor.SourceQualifiedSelection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassBrowserModelTest::RunTest(const FString& Parameters)
{
 const TStrongObjectPtr<UDnd5eClassCatalogObject> Catalog(NewObject<UDnd5eClassCatalogObject>());const auto Read=UDnd5eJsonClassLibrary::BuildCatalog(Catalog.Get(),{Primary(),Lore()});
 if (!TestTrue(TEXT("Synthetic browser catalog reads"),Read.Status==EDnd5eJsonReadStatus::Success)) { for (const auto& D:Read.Diagnostics) { AddError(D.JsonPointer+TEXT(" ")+D.Message); } return false; }
 const auto Legacy=Id(Read,Dnd5e::Category::Class,TEXT("SYN-14"),TEXT("Invented Adept")),Revised=Id(Read,Dnd5e::Category::Class,TEXT("SYN-24"));
 FDnd5eClassBrowserModel M;M.Refresh(Catalog.Get());TestEqual(TEXT("Only classes populate the root list"),M.GetClassCount(),3);
 TestTrue(TEXT("Legacy class can be selected"), M.SelectClass(Legacy));
 if (!TestEqual(TEXT("Only subclasses of the selected publication appear"), M.GetSubclasses().Num(), 2)) { return false; }
 const auto First = M.GetSubclasses()[0]->Id;
 const auto Second = M.GetSubclasses()[1]->Id;
 TestTrue(TEXT("Select both subclasses in reverse picker order"), M.SetSubclassSelected(Second, true) && M.SetSubclassSelected(First, true));
 TArray<FString> Features;
 for (const auto& Feature : M.GetFeatures()) { Features.Add(Feature.Record.Header.DisplayName); }
 TestTrue(TEXT("Subclass features follow the authored grant before the next class feature"),
  Features == TArray<FString>{TEXT("Training"), TEXT("Further Training"), TEXT("Path Gift"), TEXT("Second Gift"), TEXT("After Training")});
 M.Refresh(Catalog.Get());
 TestTrue(TEXT("Reload preserves the exact selected subclass IDs"), M.IsSubclassSelected(First) && M.IsSubclassSelected(Second));
 TestTrue(TEXT("Deselecting one subclass keeps the other"), M.SetSubclassSelected(First, false) &&
  !M.IsSubclassSelected(First) && M.IsSubclassSelected(Second) && M.GetFeatures().Num() == 4);
 TestTrue(TEXT("Changing the class publication clears comparison"), M.SelectClass(Revised) &&
  M.GetSubclasses().Num() == 1 && M.GetSubclasses()[0]->Source == TEXT("SYN-PATH24") &&
  M.GetSelectedSubclasses().IsEmpty() && M.GetFeatures().Num() == 1);
 TestFalse(TEXT("Legacy subclass cannot be attached to a revised parent"), M.SetSubclassSelected(First, true));
 M.SetFilter(TEXT("  INVENTED ADEPT  "));TestEqual(TEXT("Ordinary name filtering is case-insensitive"),M.GetRows().Num(),2);
 M.SetFilter(TEXT("Other"));TestTrue(TEXT("Filtering away the active record clears all stale details"),!M.HasClass()&&M.GetSelectedSubclasses().IsEmpty()&&M.GetFeatures().IsEmpty());
 M.SetFilter(TEXT(""));M.SelectClass(Legacy);
 auto Rows=Read.Records;Rows.RemoveAll([&](const auto& R){return R.Header.RecordId==Legacy;});TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords(Rows,Issues);M.Refresh(Catalog.Get());
 TestTrue(TEXT("Removal of the selected identity clears its snapshot"),!M.HasClass()&&M.GetFeatures().IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassBrowserDetailsTest,"Dnd5e.Classes.Editor.ReadableGrantDetails",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassBrowserDetailsTest::RunTest(const FString& Parameters)
{
 const auto R=FDnd5eJsonClassReader::ReadDocuments({Primary()});if (!TestTrue(TEXT("Details fixture reads"),R.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 const auto& C=R.Records[0];
 const FString Overview=Dnd5eClassBrowserDetails::Overview(C).ToString(),Training=Dnd5eClassBrowserDetails::Training(C).ToString(),Equipment=Dnd5eClassBrowserDetails::Equipment(C).ToString(),Spells=Dnd5eClassBrowserDetails::SpellGrants(C).ToString();
 TestTrue(TEXT("Core class values and primary alternatives are readable"),Overview.Contains(TEXT("Hit Dice: 1d8"))&&Overview.Contains(TEXT("Strength or Dexterity"))&&Overview.Contains(TEXT("Rules: 2014")));
 TestTrue(TEXT("Tool alternatives and multiclass clauses keep their grouping"),Training.Contains(TEXT("Option 1"))&&Training.Contains(TEXT("Option 2"))&&Training.Contains(TEXT("Strength 13 and (Dexterity 13 or Wisdom 13)")));
 TestTrue(TEXT("Whole equipment bundles retain quantities, currency and special equipment"),Equipment.Contains(TEXT("choose one complete bundle"))&&Equipment.Contains(TEXT("2 x Invented Blade (SYN)"))&&Equipment.Contains(TEXT("500 cp"))&&Equipment.Contains(TEXT("An authored book")));
 TestTrue(TEXT("Spell uses distinguish shared pools and each-spell uses"),Spells.Contains(TEXT("1 per day (shared pool)"))&&Spells.Contains(TEXT("1 per day per spell"))&&Spells.Contains(TEXT("spell level 2 available"))&&Spells.Contains(TEXT("Spark (SYN)"))&&Spells.Contains(TEXT("Ward (SYN)")));
 TestTrue(TEXT("Publication citations remain distinct"),Dnd5eClassBrowserDetails::Citations(C).ToString().Contains(TEXT("Also published in: ALT p. 7")));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassEditorSessionTest,"Dnd5e.Classes.Editor.SettingsAndAtomicSession",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassEditorSessionTest::RunTest(const FString& Parameters)
{
 const FString Parent=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/ClassBrowserTests")));
 const FString Root=FPaths::Combine(Parent,FGuid::NewGuid().ToString(EGuidFormats::Digits));
 if (!TestTrue(TEXT("Temporary test directory stays under the test workspace"),FPaths::IsUnderDirectory(Root,Parent))) { return false; }
 IFileManager::Get().MakeDirectory(*Root,true);ON_SCOPE_EXIT { if (FPaths::IsUnderDirectory(Root,Parent)) { IFileManager::Get().DeleteDirectory(*Root,false,true); } };
 FFileHelper::SaveStringToFile(TEXT("{\"fixture\":\"classes.json\"}"),*FPaths::Combine(Root,TEXT("index.json")));
 FFileHelper::SaveStringToFile(TEXT("{\"fixture\":\"fluff.json\"}"),*FPaths::Combine(Root,TEXT("fluff-index.json")));
 FFileHelper::SaveStringToFile(Primary().JsonText,*FPaths::Combine(Root,TEXT("classes.json")));FFileHelper::SaveStringToFile(Lore().JsonText,*FPaths::Combine(Root,TEXT("fluff.json")));
 const TStrongObjectPtr<UDnd5eEditorClassDatasetSettings> Settings(NewObject<UDnd5eEditorClassDatasetSettings>());Settings->DatasetRoot.Path=Root;Settings->DatasetNamespace=TEXT("browser-test");Settings->bIncludeSupplementary=true;
 const FString Config=FPaths::Combine(Root,TEXT("settings.ini"));Settings->SaveConfig(CPF_Config,*Config);
 const TStrongObjectPtr<UDnd5eEditorClassDatasetSettings> Restored(NewObject<UDnd5eEditorClassDatasetSettings>());Restored->LoadConfig(UDnd5eEditorClassDatasetSettings::StaticClass(),*Config);
 TestTrue(TEXT("Per-project settings round-trip without importing content into config"),Restored->DatasetRoot.Path==Root&&Restored->DatasetNamespace==TEXT("browser-test")&&Restored->bIncludeSupplementary&&Restored->GetContainerName()==TEXT("Editor"));
 const TStrongObjectPtr<UDnd5eEditorClassDatasetSubsystem> Session(NewObject<UDnd5eEditorClassDatasetSubsystem>());int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 auto Status=Session->LoadSelection(Root,TEXT("browser-test"),true).Status;
 TestTrue(TEXT("Indexed session load succeeds and broadcasts once"),Status==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==14&&Changes==1);
 TWeakObjectPtr<UDnd5eClassCatalogObject> Owned=Session->GetCatalog();CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Session ownership retains the catalog across garbage collection"),Owned.IsValid()&&Session->GetCatalog()==Owned.Get());
 FDnd5eClassRecord Before;const auto ClassIds=Session->GetCatalog()->QueryIds(TEXT("browser-test"),Dnd5e::Category::Class);Session->GetCatalog()->TryGetRecord(ClassIds[0],Before);
 FFileHelper::SaveStringToFile(TEXT("{bad"),*FPaths::Combine(Root,TEXT("classes.json")));Status=Session->LoadSelection(Root,TEXT("browser-test"),true).Status;
 TestTrue(TEXT("Failed reload preserves catalog identity, values and notifications"),Status==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Owned.Get()&&Session->GetRecordCount()==14&&Changes==1&&!Session->GetLastLoadResult().Diagnostics.IsEmpty());
 Session->Deinitialize();TestTrue(TEXT("Deinitialization releases session state"),Session->GetCatalog()==nullptr&&Session->GetRecordCount()==0&&Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::NotAttempted);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassBrowserWidgetTest,"Dnd5e.Classes.Editor.BrowserSelectionAndRefresh",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassBrowserWidgetTest::RunTest(const FString& Parameters)
{
 using EPage = SDnd5eClassBrowser::EPage;
 TestTrue(TEXT("Class browser tab is registered"),FGlobalTabmanager::Get()->HasTabSpawner(TEXT("Dnd5eClassBrowser")));
 auto* Menu=UToolMenus::Get()->FindMenu(TEXT("LevelEditor.MainMenu.Tools.Dnd5e.Characters.Dnd5eClassBrowser"));auto* Section=Menu?Menu->FindSection(TEXT("Actions")):nullptr;
 TestTrue(TEXT("Class browser commands are available under Characters"),Section&&Section->FindEntry(TEXT("Open"))&&Section->FindEntry(TEXT("Settings"))&&Section->FindEntry(TEXT("Load")));
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>():nullptr;if (!TestNotNull(TEXT("Editor session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));const TStrongObjectPtr<UDnd5eClassCatalogObject> Original(Session->GetCatalog()),Fixture(NewObject<UDnd5eClassCatalogObject>());
 ON_SCOPE_EXIT { Property->SetObjectPropertyValue_InContainer(Session,Original.Get());Session->OnCatalogChanged().Broadcast(); };
 const auto Read=UDnd5eJsonClassLibrary::BuildCatalog(Fixture.Get(),{Primary(),Lore()});if (!TestTrue(TEXT("Widget fixture builds"),Read.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Fixture.Get());const auto Widget=SNew(SDnd5eClassBrowser);
 const auto Legacy=Id(Read,Dnd5e::Category::Class,TEXT("SYN-14"),TEXT("Invented Adept")),Revised=Id(Read,Dnd5e::Category::Class,TEXT("SYN-24"));
 TestTrue(TEXT("Selection shows a source-qualified class"),Widget->SelectClassById(Legacy)&&Widget->Selection->Class.Identity.SourceId==TEXT("SYN-14"));
 TestTrue(TEXT("Overview and real progression grid retain table titles and column labels"),HasText(*Widget->Pages[EPage::Overview],TEXT("Hit Dice: 1d8"))&&HasText(*Widget->Pages[EPage::Progression],TEXT("Focus"))&&HasText(*Widget->Pages[EPage::Progression],TEXT("Level"))&&HasText(*Widget->Pages[EPage::Progression],TEXT("Points")));
 TestTrue(TEXT("Overview shows advancement, linked features and the authored progression columns"),
  HasText(*Widget->Pages[EPage::Overview], TEXT("Advancement")) && HasText(*Widget->Pages[EPage::Overview], TEXT("Prof.")) &&
  HasText(*Widget->Pages[EPage::Overview], TEXT("+2")) && HasText(*Widget->Pages[EPage::Overview], TEXT("Points")) &&
  HasText(*Widget->Pages[EPage::Overview], TEXT("Spell Slots")) && HasText(*Widget->Pages[EPage::Overview], TEXT("2nd")) &&
  HasText(*Widget->Pages[EPage::Overview], TEXT("id=\"dnd5e-reference\"")));
 TestTrue(TEXT("The outline has a row for each declared feature"), Widget->FeatureOutline->GetChildren()->Num() == 3);
 Widget->JumpToFeature(1);
 TestTrue(TEXT("Jumping from the outline keeps the feature reader in Overview"), Widget->GetActivePage() == EPage::Overview);
 Widget->ShowPage(EPage::Overview);
 TestTrue(TEXT("Features and grants are rendered from declared data"),HasText(*Widget->Pages[EPage::Overview],TEXT("Training details."))&&HasText(*Widget->Pages[EPage::Grants],TEXT("500 cp"))&&!HasText(*Widget->Pages[EPage::Overview],TEXT("Unlinked Secret")));
 TestTrue(TEXT("Class lore is rendered"),HasText(*Widget->Pages[EPage::Lore],TEXT("Adept lore.")));
 TestTrue(TEXT("Inline feature references render as hyperlinks"), HasText(*Widget->Pages[EPage::Overview], TEXT("id=\"dnd5e-reference\"")));
 Widget->SearchBox->SetText(FText::FromString(TEXT("Adept")));
 Widget->SelectClassById(Legacy);
 Widget->ShowPage(EPage::References);
 const auto Link = FindReferenceLink(Widget->Pages[EPage::References].ToSharedRef(), TEXT("Further Training | SYN-14"));
 if (TestTrue(TEXT("References page has a source-qualified feature hyperlink"), Link.IsValid()))
 {
  const auto Tooltip = Link->GetToolTip();
  if (TestTrue(TEXT("Feature link has a hover preview"), Tooltip.IsValid()))
  {
   Tooltip->OnOpening();
   TestTrue(TEXT("Feature tooltip displays the target publication and description"),
    HasText(*Tooltip->AsWidget(), TEXT("SYN-14")) && HasText(*Tooltip->AsWidget(), TEXT("Further training details.")));
   Tooltip->OnClosed();
  }
  Link->SimulateClick();
  const auto* Window = FSlateApplication::Get().GetTopLevelWindows().FindByPredicate(
   [](const auto& Entry) { return Entry->GetTitle().ToString() == TEXT("Further Training"); });
  TestTrue(TEXT("Feature click opens a window and preserves the class, search and page"),
   Window && HasText(*(*Window)->GetContent(), TEXT("Further training details.")) &&
   Widget->Model.GetClass().Header.RecordId == Legacy && Widget->SearchBox->GetText().ToString() == TEXT("Adept") &&
   Widget->GetActivePage() == EPage::References);
 }
 Widget->ShowPage(EPage::Overview);
 const auto FirstSubclass = Widget->Model.GetSubclasses()[0]->Id;
 const auto SecondSubclass = Widget->Model.GetSubclasses()[1]->Id;
 Widget->SubclassChanged(ECheckBoxState::Checked, SecondSubclass);
 Widget->SubclassChanged(ECheckBoxState::Checked, FirstSubclass);
 TestTrue(TEXT("Both subclass features appear below advancement in Overview"),
  Widget->Selection->Subclasses.Num() == 2 && HasText(*Widget->Pages[EPage::Overview], TEXT("Legacy path gift.")) &&
  HasText(*Widget->Pages[EPage::Overview], TEXT("Second path gift.")) && HasText(*Widget->Pages[EPage::Lore], TEXT("Path lore.")));
 Widget->SubclassChanged(ECheckBoxState::Unchecked, FirstSubclass);
 TestTrue(TEXT("Disabling a subclass removes only its own feature"),
  !HasText(*Widget->Pages[EPage::Overview], TEXT("Legacy path gift.")) && HasText(*Widget->Pages[EPage::Overview], TEXT("Second path gift.")));
 Widget->SelectClassById(Revised);
 TestTrue(TEXT("Changing publication clears stale subclass features"), Widget->Selection->Subclasses.IsEmpty() &&
  HasText(*Widget->Pages[EPage::Overview], TEXT("Revised training details.")) &&
  !HasText(*Widget->Pages[EPage::Overview], TEXT("Second path gift.")));
 Widget->SearchBox->SetText(FText::FromString(TEXT("Other")));TestTrue(TEXT("Hidden selection clears details"),!Widget->Model.HasClass()&&Widget->Selection->Class.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("ID navigation clears an incompatible name filter"),Widget->SelectClassById(Legacy)&&Widget->SearchBox->GetText().IsEmpty());
 Widget->InspectFeature(Id(Read,Dnd5e::Category::ClassFeature,TEXT("SYN-14"),TEXT("Training")));TestTrue(TEXT("Inspect selects the full feature without editing the catalog"),Widget->Selection->Feature.Header.DisplayName==TEXT("Training")&&Widget->GetActivePage() == EPage::Typed);
 const auto Weak=MakeWeakObjectPtr(Widget->Selection.Get());CollectGarbage(RF_NoFlags);TestTrue(TEXT("Read-only detail backing object survives GC"),Weak.IsValid());
 auto Changed=Read.Records;auto* Feature=Changed.FindByPredicate([](const auto& R){return R.Header.DisplayName==TEXT("Training");});Feature->Header.DisplayName=TEXT("Updated Training");
 TArray<FDnd5eDiagnostic> Issues;Fixture->ReplaceRecords(Changed,Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload refreshes selected snapshots rather than showing stale cards"),Widget->Model.HasClass()&&HasText(*Widget->Pages[EPage::Overview],TEXT("Updated Training"))&&Widget->Selection->Feature.Header.DisplayName.IsEmpty());
 Changed.RemoveAll([&](const auto& R){return R.Header.RecordId==Legacy;});Fixture->ReplaceRecords(Changed,Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Removing the selected class clears all current details"),!Widget->Model.HasClass()&&Widget->Selection->Class.Header.DisplayName.IsEmpty());
 for (int32 Index = 0; Index < static_cast<int32>(EPage::Count); ++Index)
 {
  const auto Page = static_cast<EPage>(Index);
  Widget->ShowPage(Page);
  TestTrue(TEXT("All browser pages remain accessible"), Widget->GetActivePage() == Page);
 }
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassBrowserLocalTest,"Dnd5e.Classes.Editor.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassBrowserLocalTest::RunTest(const FString& Parameters)
{
 FString Root;if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eClassesRoot="),Root)) { AddInfo(TEXT("No supplied class directory; synthetic browser tests remain portable."));return true; }
 const TStrongObjectPtr<UDnd5eClassCatalogObject> Catalog(NewObject<UDnd5eClassCatalogObject>());const auto Read=UDnd5eJsonClassLibrary::LoadCatalog(Catalog.Get(),Root,TEXT("browser-local"),true);
 if (!TestTrue(TEXT("Full browser source snapshot loads"),Read.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 FDnd5eClassBrowserModel Model;Model.Refresh(Catalog.Get());TestEqual(TEXT("All thirty class/publication rows are browsable"),Model.GetClassCount(),30);int32 Subclasses=0;
 const auto Rows=Model.GetRows();for (const auto& R:Rows)
 {
  Model.SelectClass(R->Id);const auto Subs=Model.GetSubclasses();Subclasses+=Subs.Num();
  for (const auto& S:Subs) { TestTrue(TEXT("Every subclass can be selected in its exact parent context"),Model.SetSubclassSelected(S->Id, true)); }
  for (const auto& F:Model.GetFeatures()) { TestTrue(TEXT("Every displayed declared feature resolves in the complete snapshot"),F.bResolved); }
 }
 TestEqual(TEXT("All three hundred thirty subclasses have a browsable parent"),Subclasses,330);
 return !HasAnyErrors();
}
#endif
