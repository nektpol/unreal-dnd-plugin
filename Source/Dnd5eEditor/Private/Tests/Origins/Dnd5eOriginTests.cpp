#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Readers/Origins/Dnd5eJsonOriginLibrary.h"
#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eTags.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Origins/Dnd5eOriginContentLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Browser/Origins/SDnd5eOriginBrowser.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/IToolTip.h"
#include "Widgets/SWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/ScopeExit.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOriginSnapshot,"Dnd5e.Origins.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOriginSnapshot::RunTest(const FString& Parameters)
{
 FString Root;if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eOriginsRoot="),Root)) { AddInfo(TEXT("No local origin root supplied."));return true; }
 const FString NS=TEXT("origin-local");
 TStrongObjectPtr<UDnd5eOriginCatalogObject> Catalog(NewObject<UDnd5eOriginCatalogObject>());
 const auto Result=UDnd5eJsonOriginLibrary::LoadCatalog(Catalog.Get(),Root,NS,true);
 int32 FeatureBlocks=0,Unsupported=0,Preserved=0,Subspecies=0,Equipment=0,FeatGrants=0,SpellSets=0,Images=0;
 for (const auto& D:Result.Diagnostics)
 {
  if (D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")) { ++Unsupported; }
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")) { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 if (!TestTrue(TEXT("Full origin dataset imports"),Result.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 const int32 Species=Catalog->QueryIds(NS,Dnd5e::Category::Species).Num(),Backgrounds=Catalog->QueryIds(NS,Dnd5e::Category::Background).Num();
 for (const auto& R:Result.Records)
 {
  FeatureBlocks+=R.FeatureBlockIndices.Num();Preserved+=R.PreservedFields.Num();Subspecies+=R.bIsSubspecies&&!R.bIsGeneratedVersion;
  Equipment+=R.StartingEquipment.Choices.Num();FeatGrants+=R.FeatAlternatives.Num();SpellSets+=R.AdditionalSpells.Num();Images+=R.SupplementaryContent.Images.Num();
  FDnd5eOriginRecord Copy;TestTrue(TEXT("Every record is addressable"),Catalog->TryGetRecord(R.Header.RecordId,Copy)&&Copy.Identity.Name==R.Identity.Name);
  TestFalse(TEXT("Template variables expanded"),R.bIsGeneratedVersion&&R.SourceRecordJson.Contains(TEXT("{{")));
 }
 const FString Report=FString::Printf(TEXT("Metric\tCount\nSpeciesIncludingVariants\t%d\nPrimarySubspecies\t%d\nBackgrounds\t%d\nVersions\t%d\nCopies\t%d\nAttachments\t%d\nUnmatched\t%d\nImages\t%d\nEquipmentGroups\t%d\nFeatAlternatives\t%d\nSpellSets\t%d\nPreservedFields\t%d\nUnsupportedContent\t%d\nFeatureBlocks\t%d\n"),Species,Subspecies,Backgrounds,Result.VersionsGenerated,Result.CopiesResolved,Result.SupplementsAttached,Result.UnmatchedSupplements,Images,Equipment,FeatGrants,SpellSets,Preserved,Unsupported,FeatureBlocks);
 const FString Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/OriginAudit"));IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate coverage"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 TestEqual(TEXT("Species with subraces and versions"),Species,361);TestEqual(TEXT("Subraces"),Subspecies,98);TestEqual(TEXT("Backgrounds"),Backgrounds,175);
 TestEqual(TEXT("All generated versions"),Result.VersionsGenerated,103);TestEqual(TEXT("Primary copies"),Result.CopiesResolved,43);TestEqual(TEXT("Unmatched supplements"),Result.UnmatchedSupplements,0);
 TestTrue(TEXT("Background features identified"),FeatureBlocks>=96);TestEqual(TEXT("No unknown declarations"),Preserved,0);TestEqual(TEXT("No unsupported Content"),Unsupported,0);return true;
}
namespace Dnd5eOriginTests
{
 FDnd5eJsonDocument Document(const FString& Text)
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("synthetic");D.Context.RelativeFilePath=TEXT("origins.json");D.JsonText=Text;return D;
 }
 FDnd5eJsonDocument Fixture()
 {
  return Document(TEXT(R"json({
   "subrace":[{"raceName":"Cloud","raceSource":"SYN","source":"SYN","ability":[{"wis":1}],"entries":[{"type":"entries","name":"Rain","data":{"overwrite":"Sky"},"entries":["Overcast."]}],
    "_versions":[{"_abstract":{"name":"Cloud ({{hue}})","source":"SYN","_mod":{"entries":{"mode":"replaceArr","replace":"Rain","items":"{{hue}} rain."}}},"_implementations":[{"_variables":{"hue":"Grey"},"resist":["cold"]},{"_variables":{"hue":"Rose"},"resist":["fire"]}]}]},
    {"name":"North","source":"ALT","raceName":"Cloud","raceSource":"SYN","overwrite":{"ability":true},"ability":[{"int":1}],"darkvision":null}],
   "race":[{"name":"Cloud","source":"SYN","size":["S","M"],"speed":{"walk":30,"fly":true},"ability":[{"dex":2,"str":-1}],"age":{"mature":0,"max":100},"darkvision":60,
    "entries":[{"type":"entries","name":"Sky","entries":["Clear."]}],"additionalSpells":[{"innate":{"3":{"daily":{"pb":["rain|SYN"]}}}}]},
    {"name":"Cloud","source":"ALT","_copy":{"name":"Cloud","source":"SYN","_mod":{"entries":{"mode":"prependArr","items":"Start."}}}}],
   "background":[{"name":"Cloud","source":"SYN","hasFluff":true,"hasFluffImages":false,"ability":[{"choose":{"weighted":{"from":["int","wis","cha"],"weights":[2,1]}}}],
    "startingEquipment":[{"_":[{"item":"bag|SYN","displayName":"Travel bag","containsValue":100},{"special":"Silk","worthValue":20}]},{"a":[{"value":100}],"b":["staff|SYN"]}],
    "prerequisite":[{"campaign":["Example"]}],"feats":[{"gift|SYN":true},{"anyFromCategory":{"category":["O"]}}],"fromFeature":{"feats":true},
    "entries":[{"type":"entries","name":"Gift","data":{"isFeature":true},"entries":["Meet {@race Cloud|SYN}."]},{"type":"hr"},{"type":"list","items":[{"type":"itemSpell","name":"Always","entry":"{@spell Rain|SYN}"}]}]}],
   "raceFluff":[{"name":"Cloud (Base)","source":"SYN","entries":["Base lore."]},{"name":"Cloud","source":"SYN","_copy":{"name":"Cloud (Base)","source":"SYN","_mod":{"images":{"mode":"prependArr","items":{"type":"image","href":{"type":"internal","path":"synthetic.png"}}}}}}],
   "backgroundFluff":[{"name":"Cloud","source":"SYN","entries":["Background lore."]}]
  })json"));
 }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOriginReaderTest,"Dnd5e.Origins.Reader.InheritanceAndVersions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOriginReaderTest::RunTest(const FString& Parameters)
{
 const auto R=FDnd5eJsonOriginReader::ReadDocuments({Dnd5eOriginTests::Fixture()});
 for (const auto& D:R.Diagnostics) { if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")) { AddError(D.JsonPointer+TEXT(" ")+D.Message); } }
 if (!TestEqual(TEXT("Five authored and two generated"),R.Records.Num(),7)) { return false; }
 const auto& Base=R.Records[0];const auto& Child=R.Records[2];const auto& Other=R.Records[3];const auto& Background=R.Records[4];
 TestTrue(TEXT("Unnamed child keeps the name and has a distinct base"),Base.Header.DisplayName==TEXT("Cloud (Base)")&&Child.Header.DisplayName==TEXT("Cloud")&&Child.ParentSpecies==Base.Header.RecordId);
 TestTrue(TEXT("Child inherits movement and real zero ages"),Child.Species.Speeds.Num()==2&&Child.Species.Speeds[1].bEqualsWalk&&Child.Species.MatureYears==0);
 TestTrue(TEXT("Merge and overwrite remain distinct"),Child.AbilityIncreases.Num()==1&&Child.AbilityIncreases[0].Fixed.Num()==3&&Other.AbilityIncreases.Num()==1&&Other.AbilityIncreases[0].Fixed.Num()==1&&Other.Senses.IsEmpty());
 TestTrue(TEXT("Proficiency bonus usage"),Child.AdditionalSpells.Num()==1&&Child.AdditionalSpells[0].Grants.Num()==1&&Child.AdditionalSpells[0].Grants[0].Usage.bUseProficiencyBonus);
 TestTrue(TEXT("Entry overwrite leaves originals intact"),Dnd5eBrowserText::FormatDescription(Base.Description).ToString().Contains(TEXT("Clear."))&&Child.Description.Num()==1&&Dnd5eBrowserText::FormatDescription(Child.Description).ToString().Contains(TEXT("Overcast.")));
 TestTrue(TEXT("Generated siblings do not mutate each other"),R.Records[5].VersionParent==Child.Header.RecordId&&R.Records[5].SourceRecordJson.Contains(TEXT("Grey rain."))&&!R.Records[5].SourceRecordJson.Contains(TEXT("Rose"))&&R.Records[6].SourceRecordJson.Contains(TEXT("Rose rain.")));
 TestTrue(TEXT("Category-qualified copied lore"),Child.SupplementaryContent.Images.Num()==1&&Background.SupplementaryContent.Images.IsEmpty()&&Dnd5eBrowserText::FormatDescription(Background.SupplementaryContent.Entries).ToString()==TEXT("Background lore."));
 TestTrue(TEXT("Feature location and independent availability hints"),Background.FeatureBlockIndices==TArray<int32>{0}&&Background.SupplementaryTextHint==EDnd5eDataAvailability::Present&&Background.SupplementaryImagesHint==EDnd5eDataAvailability::Absent);
 TestTrue(TEXT("Weighted abilities"),Background.AbilityIncreases.Num()==1&&Background.AbilityIncreases[0].Weights==TArray<int32>{2,1});
 TestTrue(TEXT("Fixed and filtered feat alternatives"),Background.FeatAlternatives.Num()==2&&Background.FeatAlternatives[0].Fixed.SourceId==TEXT("SYN")&&Background.FeatAlternatives[1].Categories.Contains(TEXT("O")));
 const auto& Equipment=Background.StartingEquipment.Choices;
 if (!TestTrue(TEXT("Unconditional and choice groups"),Equipment.Num()==2&&!Equipment[0].bChoose&&Equipment[1].bChoose&&Equipment[0].Options.Num()==1&&Equipment[0].Options[0].Items.Num()==2)) { return false; }
 const auto& Items=Equipment[0].Options[0].Items;
 TestTrue(TEXT("Contained money and worth are distinct"),Items[0].DisplayName==TEXT("Travel bag")&&Items[0].ContainedMoney.Num()==1&&Items[0].ContainedMoney[0].Amount.Integer==100&&Items[1].Worth.Num()==1&&Items[1].Worth[0].Amount.Integer==20);
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOriginCatalogTest,"Dnd5e.Origins.Catalog.QualifiedReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOriginCatalogTest::RunTest(const FString& Parameters)
{
 const TStrongObjectPtr<UDnd5eOriginCatalogObject> Catalog(NewObject<UDnd5eOriginCatalogObject>());
 const auto R=UDnd5eJsonOriginLibrary::BuildCatalog(Catalog.Get(),{Dnd5eOriginTests::Fixture()});
 if (!TestEqual(TEXT("Build catalog"),Catalog->GetRecordCount(),7)) { return false; }
 const auto& Background=R.Records[4];const auto& Child=R.Records[2];auto Selector=Child.Identity;
 TArray<FDnd5eRecordId> Matches;TArray<FDnd5eDiagnostic> Issues;FDnd5eOriginRecord Found;
 const auto NS=Child.Header.RecordId.DatasetNamespace;
 TestTrue(TEXT("Explicit publication narrows species"),Catalog->MatchSelector(NS,Selector,Matches)==EDnd5eOptionMatchStatus::Matched&&Matches.Num()==1&&Matches[0]==Child.Header.RecordId);
 Selector.bHasSource=false;Selector.SourceId.Reset();
 TestTrue(TEXT("Omitted publication returns candidates without selecting"),Catalog->MatchSelector(NS,Selector,Matches)==EDnd5eOptionMatchStatus::MissingSource&&Matches.Num()==2);
 TestTrue(TEXT("Foreign namespaces stay isolated"),Catalog->MatchSelector(TEXT("another"),Child.Identity,Matches)==EDnd5eOptionMatchStatus::NoMatch&&Matches.IsEmpty());
 TArray<FDnd5eContentReferenceOccurrence> Refs;
 TestTrue(TEXT("Collect narrative and grant references"),UDnd5eOriginContentLibrary::CollectOriginReferences(Background,Refs,Issues));
 const auto* Target=Refs.FindByPredicate([](const auto& O){return O.Reference.TargetSelector.Category==Dnd5e::Category::Species;});
 if (!TestNotNull(TEXT("Species selector collected from prose"),Target)) { return false; }
 auto Ref=Target->Reference;
 TestTrue(TEXT("Qualified token resolves to child, not background or base"),Ref.bHasTargetRecordId&&Catalog->ResolveReference(NS,Ref,Found,Matches)==EDnd5eOptionMatchStatus::Matched&&Found.Header.RecordId==Child.Header.RecordId);
 Ref.TargetRecordId=Background.Header.RecordId;
 TestTrue(TEXT("Conflicting evidence resets output"),Catalog->ResolveReference(NS,Ref,Found,Matches)==EDnd5eOptionMatchStatus::InvalidInput&&Matches.IsEmpty()&&Found.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Fixed and item grants are collected"),Refs.ContainsByPredicate([](const auto& O){return O.ContentPath==TEXT("/FeatAlternatives/0/Fixed");})&&Refs.ContainsByPredicate([](const auto& O){return O.ContentPath.StartsWith(TEXT("/StartingEquipment/Choices/"));}));
 auto Broken=Background;Broken.FeatAlternatives[0].Fixed.Name.Reset();
 TestTrue(TEXT("Late malformed grant clears prior occurrences"),!UDnd5eOriginContentLibrary::CollectOriginReferences(Broken,Refs,Issues)&&Refs.IsEmpty()&&!Issues.IsEmpty());
 TestFalse(TEXT("Reject orphaned subspecies"),Catalog->ReplaceRecords({Child},Issues));
 TestFalse(TEXT("Reject duplicate IDs"),Catalog->ReplaceRecords({Background,Background},Issues));
 Broken=Background;Broken.AbilityIncreases[0].Weights.Add(1);
 TestFalse(TEXT("Reject inconsistent weights"),Catalog->ReplaceRecords({Broken},Issues));
 TestTrue(TEXT("Failed replacement retains old records"),Catalog->GetRecordCount()==7&&Catalog->TryGetRecord(Child.Header.RecordId,Found));
 TestNotNull(TEXT("Blueprint reference collection"),UDnd5eOriginContentLibrary::StaticClass()->FindFunctionByName(TEXT("CollectOriginReferences")));
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eInvalidOriginTest,"Dnd5e.Origins.Reader.AtomicFailures",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eInvalidOriginTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eOriginTests;
 const TStrongObjectPtr<UDnd5eOriginCatalogObject> Catalog(NewObject<UDnd5eOriginCatalogObject>());
 UDnd5eJsonOriginLibrary::BuildCatalog(Catalog.Get(),{Fixture()});
 for (const TCHAR* Invalid:{
  TEXT(R"({"subrace":[{"name":"North","source":"S","raceName":"Cloud","raceSource":"S"}]})"),
  TEXT(R"({"race":[{"name":"A","source":"S","_copy":{"name":"B","source":"S"}},{"name":"B","source":"S","_copy":{"name":"A","source":"S"}}]})"),
  TEXT(R"({"race":[{"name":"A","source":"S","soundClip":{"type":"internal","path":"../outside"}}]})"),
  TEXT(R"({"race":[{"name":"A","source":"S","speed":{"walk":true}}]})"),
  TEXT(R"({"race":[{"name":"A","source":"S","_versions":[{"_abstract":{"name":"{{bad}}","source":"S"},"_implementations":[{"_variables":{}}]}]}]})"),
  TEXT(R"({"race":[{"name":"A","source":"S","_versions":[{"name":"A","source":"S"}]}]})"),
  TEXT(R"({"race":[{"name":"A","source":"S","entries":[]},{"name":"B","source":"S","_copy":{"name":"A","source":"S","_mod":{"entries":{"mode":"insertArr","index":9,"items":"x"}}}}]})"),
  TEXT(R"({"background":[{"name":"OK","source":"S"},{"name":"B","source":"S","ability":[{"choose":{"weighted":{"from":["int"],"weights":[2,1]}}}]}]})"),
  TEXT(R"({"background":[{"name":"B","source":"S","startingEquipment":[{"_":[{"item":"x|S","containsValue":-1}]}]}]})")})
 {
  const auto R=UDnd5eJsonOriginLibrary::BuildCatalog(Catalog.Get(),{Document(Invalid)});
  TestTrue(TEXT("Invalid input fails atomically with diagnostics"),R.Status==EDnd5eJsonReadStatus::Failure&&!R.Diagnostics.IsEmpty()&&R.Records.IsEmpty()&&R.VersionsGenerated==0&&Catalog->GetRecordCount()==7);
 }
 const auto Extra=FDnd5eJsonOriginReader::ReadDocuments({Document(TEXT(R"({"race":[{"name":"A","source":"S","future":{"count":2}}]})"))});
 TestTrue(TEXT("Future declarations remain explicit"),Extra.Records.Num()==1&&Extra.Records[0].PreservedFields.Num()==1&&Extra.Records[0].PreservedFields[0].Field==TEXT("future")&&!Extra.Diagnostics.IsEmpty());
 return !HasAnyErrors();
}
namespace
{
 bool ContainsBrowserText(SWidget& Widget, const FString& Text)
 {
  if (Widget.GetType() == TEXT("STextBlock")) { return static_cast<STextBlock&>(Widget).GetText().ToString().Contains(Text); }
  if (Widget.GetType() == TEXT("SRichTextBlock")) { return static_cast<SRichTextBlock&>(Widget).GetText().ToString().Contains(Text); }
  auto* Children = Widget.GetChildren();
  for (int32 Index = 0; Index < Children->Num(); ++Index)
  {
   if (ContainsBrowserText(*Children->GetChildAt(Index), Text)) { return true; }
  }
  return false;
 }

 TSharedPtr<SButton> FindOriginLink(const TSharedRef<SWidget>& Widget, const TCHAR* Label)
 {
  if (Widget->GetTag() == FName(TEXT("Dnd5eOriginReference")) && ContainsBrowserText(*Widget, Label))
  {
   return StaticCastSharedRef<SButton>(Widget);
  }
  auto* Children = Widget->GetChildren();
  for (int32 Index = 0; Index < Children->Num(); ++Index)
  {
   if (auto Link = FindOriginLink(Children->GetChildAt(Index), Label)) { return Link; }
  }
  return nullptr;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOriginBrowserTest,"Dnd5e.Origins.Editor.SelectionAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOriginBrowserTest::RunTest(const FString& Parameters)
{
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorOriginDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Origin session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 auto* OptionProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Options"));
 if (!Property||!OptionProperty) { AddError(TEXT("Missing session properties."));return false; }
 TStrongObjectPtr<UDnd5eOriginCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eOriginCatalogObject>());
 TStrongObjectPtr<UDnd5eOptionCatalogObject> SavedOptions(Session->GetOptionCatalog()),Options(NewObject<UDnd5eOptionCatalogObject>());
 ON_SCOPE_EXIT { Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());OptionProperty->SetObjectPropertyValue_InContainer(Session,SavedOptions.Get());Session->OnCatalogChanged().Broadcast(); };
 const auto Read=UDnd5eJsonOriginLibrary::BuildCatalog(Catalog.Get(),{Dnd5eOriginTests::Fixture()});
 const auto OptionResult=UDnd5eJsonOptionLibrary::BuildCatalog(Options.Get(),{Dnd5eOriginTests::Document(TEXT(R"({"feat":[{"name":"Gift","source":"SYN","entries":["An example gift."]}]})"))});
 if (!TestTrue(TEXT("Fixtures load"),Read.Records.Num()==7&&OptionResult.Records.Num()==1)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());OptionProperty->SetObjectPropertyValue_InContainer(Session,Options.Get());
 const auto Widget=SNew(SDnd5eOriginBrowser);
 TestEqual(TEXT("All names initially visible"),Widget->Rows.Num(),7);
 const auto Id=Read.Records[4].Header.RecordId;
 TestTrue(TEXT("Select exact background"),Widget->SelectById(Id)&&Widget->Selection->Record.Identity.Category==Dnd5e::Category::Background);
 TestTrue(TEXT("Overview, choices, lore and reference pages populated"),Widget->Pages[0]->GetChildren()->Num()>1&&Widget->Pages[1]->GetChildren()->Num()>2&&Widget->Pages[2]->GetChildren()->Num()>0&&Widget->Pages[4]->GetChildren()->Num()>0);
 TestTrue(TEXT("A background shows its weighted ability declaration first"),
  ContainsBrowserText(*Widget->Pages[0]->GetChildren()->GetChildAt(0), TEXT("Ability Scores")) &&
  ContainsBrowserText(*Widget->Pages[0]->GetChildren()->GetChildAt(0), TEXT("assign +2, +1")));
 TestTrue(TEXT("Overview links an exact species and keeps the unloaded spell as text"),
  ContainsBrowserText(*Widget->Pages[0], TEXT("id=\"dnd5e-reference\"")) &&
  ContainsBrowserText(*Widget->Pages[0], TEXT("Rain")));
 Widget->FilterChanged(FText::FromString(TEXT("Cloud")));
 Widget->ShowPage(1);
 const auto FeatLink = FindOriginLink(Widget->Pages[1].ToSharedRef(), TEXT("Gift"));
 if (!TestTrue(TEXT("An attached feat from the origin option catalog is clickable"), FeatLink.IsValid())) { return false; }
 const auto Tooltip = FeatLink->GetToolTip();
 if (!TestTrue(TEXT("Feat link has a tooltip"), Tooltip.IsValid())) { return false; }
 Tooltip->OnOpening();
 TestTrue(TEXT("Tooltip shows the feat description"), ContainsBrowserText(*Tooltip->AsWidget(), TEXT("An example gift.")));
 Tooltip->OnClosed();
 FeatLink->SimulateClick();
 const auto* Window = FSlateApplication::Get().GetTopLevelWindows().FindByPredicate(
  [](const auto& Entry) { return Entry->GetTitle().ToString() == TEXT("Gift"); });
 TestTrue(TEXT("Feat window keeps the current background, filter and page"),
  Window && ContainsBrowserText(*(*Window)->GetContent(), TEXT("An example gift.")) &&
  Widget->Selection->Record.Header.RecordId == Id && Widget->Filter == TEXT("Cloud") && Widget->Switcher->GetActiveWidgetIndex() == 1);

 const auto Subspecies = Read.Records[2].Header.RecordId;
 TestTrue(TEXT("Select the source-qualified subspecies"), Widget->SelectById(Subspecies));
 TestTrue(TEXT("A species shows inherited ability adjustments before other facts"),
  ContainsBrowserText(*Widget->Pages[0]->GetChildren()->GetChildAt(0), TEXT("Ability Scores")) &&
  ContainsBrowserText(*Widget->Pages[0]->GetChildren()->GetChildAt(0), TEXT("Dexterity +2")) &&
  ContainsBrowserText(*Widget->Pages[0]->GetChildren()->GetChildAt(0), TEXT("Strength -1")));
 Widget->ShowPage(4);
 const auto BaseLink = FindOriginLink(Widget->Pages[4].ToSharedRef(), TEXT("Base species"));
 if (!TestTrue(TEXT("Base species is an exact preview link"), BaseLink.IsValid())) { return false; }
 BaseLink->SimulateClick();
 const auto* BaseWindow = FSlateApplication::Get().GetTopLevelWindows().FindByPredicate(
  [](const auto& Entry) { return Entry->GetTitle().ToString() == TEXT("Cloud (Base)"); });
 TestTrue(TEXT("Parent link opens the base species without selecting it"),
  BaseWindow && ContainsBrowserText(*(*BaseWindow)->GetContent(), TEXT("Clear.")) &&
  Widget->Selection->Record.Header.RecordId == Subspecies && Widget->Switcher->GetActiveWidgetIndex() == 4);
 Widget->SelectById(Id);
 TestFalse(TEXT("Artwork lazy"),Widget->bImagesBuilt);Widget->ShowPage(3);
 TestTrue(TEXT("Image fallback displays"),Widget->bImagesBuilt&&Widget->Pages[3]->GetChildren()->Num()==1);
 Widget->ShowPage(5);CollectGarbage(RF_NoFlags);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Exact selection survives reload and garbage collection"),Widget->Selection->Record.Header.RecordId==Id&&Widget->Switcher->GetActiveWidgetIndex()==5);
 Widget->SetCategory(Dnd5e::Category::Species);TestTrue(TEXT("Species only"),Widget->Rows.Num()==6&&Widget->Selection->Record.Identity.Category==Dnd5e::Category::Species);
 Widget->FilterChanged(FText::FromString(TEXT("no matching entry")));TestTrue(TEXT("Filter clears hidden inspector"),Widget->Rows.IsEmpty()&&Widget->Selection->Record.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Related navigation clears incompatible filters"),Widget->SelectById(Id)&&Widget->Rows.Num()==7);
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Removal clears all pages"),Widget->Rows.IsEmpty()&&!Widget->Selection->Record.Identity.Category.IsValid()&&Widget->Pages[4]->GetChildren()->Num()==0);
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOriginSessionTest,"Dnd5e.Origins.Local.LinksArtworkAndReload",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOriginSessionTest::RunTest(const FString& Parameters)
{
 FString Root;if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eOriginsRoot="),Root)) { AddInfo(TEXT("No local origin root supplied."));return true; }
 FString ArtRoot;const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eBestiaryArtworkRoot="),ArtRoot);
 TStrongObjectPtr<UDnd5eEditorOriginDatasetSubsystem> Session(NewObject<UDnd5eEditorOriginDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const FString NS=TEXT("origin-local");
 if (!TestTrue(TEXT("Load origin and option catalogs"),Session->LoadSelection(Root,NS,true,Root).Status==EDnd5eJsonReadStatus::Success&&Changes==1&&Session->GetCatalog()&&Session->GetOptionCatalog())) { return false; }
 auto* Catalog=Session->GetCatalog();auto* Options=Session->GetOptionCatalog();
 int32 BackgroundReprints=0,UnqualifiedSpecies=0;
 for (const auto& OptionId:Options->QueryIds(NS,Dnd5e::Category::CharacterOption))
 {
  FDnd5eCharacterOption Definition;
  if (!TestTrue(TEXT("Creation option exists"),Options->TryGetRecord(OptionId,Definition))) { continue; }
  for (const auto& Group:Definition.Prerequisites)
  {
   for (const auto& Condition:Group.AllOf)
   {
    for (const auto& Choice:Condition.Choices)
    {
     TArray<FDnd5eRecordId> Candidates;
     if (Choice.Selector.Category==Dnd5e::Category::Species&&Catalog->MatchSelector(NS,Choice.Selector,Candidates)==EDnd5eOptionMatchStatus::MissingSource) { ++UnqualifiedSpecies; }
    }
   }
  }
  for (const auto& Target:Definition.ReprintSelectors)
  {
   TArray<FDnd5eRecordId> Matches;
   if (Catalog->MatchSelector(NS,Target,Matches)==EDnd5eOptionMatchStatus::Matched&&Matches.Num()==1&&Matches[0].Category==Dnd5e::Category::Background) { ++BackgroundReprints; }
  }
 }
 TestEqual(TEXT("Species prerequisites keep their omitted publication"),UnqualifiedSpecies,6);
 TestEqual(TEXT("Both creation reprints resolve to supplied backgrounds"),BackgroundReprints,2);
 int32 Occurrences=0,Fixed=0,Matched=0,Decoded=0,OriginLinks=0,Omitted=0,Missing=0;
 TSet<FString> Images;
 for (const auto& Id:Catalog->QueryIds(NS,FGameplayTag{}))
 {
  FDnd5eOriginRecord R;Catalog->TryGetRecord(Id,R);TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("All declarations traversable"),UDnd5eOriginContentLibrary::CollectOriginReferences(R,Refs,Issues));Occurrences+=Refs.Num();
  for (const auto& Occurrence:Refs)
  {
   const auto& Ref=Occurrence.Reference;TArray<FDnd5eRecordId> Matches;
   if (Occurrence.ContentPath.StartsWith(TEXT("/FeatAlternatives/")))
   {
    ++Fixed;FDnd5eCharacterOption Definition;
    if (Options->ResolveReference(NS,Ref,Definition,Matches)==EDnd5eOptionMatchStatus::Matched) { ++Matched; }
    else { AddError(TEXT("Unmatched fixed feat: ")+Ref.TargetSelector.Name+TEXT(" | ")+Ref.TargetSelector.SourceId); }
   }
   if (Dnd5e::Origins::IsCategory(Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category))
   {
    FDnd5eOriginRecord Definition;const auto Status=Catalog->ResolveReference(NS,Ref,Definition,Matches);
    if (Status==EDnd5eOptionMatchStatus::Matched) { ++OriginLinks; }
    else if (Status==EDnd5eOptionMatchStatus::MissingSource) { ++Omitted;TestTrue(TEXT("No guessed publication"),Definition.Header.DisplayName.IsEmpty()); }
    else { ++Missing;AddInfo(TEXT("Absent target: ")+Ref.TargetSelector.Name+TEXT(" | ")+Ref.TargetSelector.SourceId); }
   }
  }
  for (const auto& B:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent I;if (!UDnd5eContentLibrary::TryGetImage(B,I)||I.Resource.Kind!=EDnd5eMediaReferenceKind::DatasetRelative||Images.Contains(I.Resource.RelativePath)) { continue; }
   Images.Add(I.Resource.RelativePath);
   if (bArtwork)
   {
    const auto Art=Dnd5eBrowserArtwork::LoadLocal(I.Resource,ArtRoot,160);
    if (Art) { ++Decoded; }else { AddError(TEXT("Missing or unreadable local origin artwork: ")+I.Resource.RelativePath); }
   }
  }
 }
 TestTrue(TEXT("Fixed feat grants resolve"),Fixed>0&&Fixed==Matched);
 TestTrue(TEXT("Species and background links resolve"),OriginLinks>0&&Missing==0);
 if (bArtwork) { TestTrue(TEXT("All linked artwork decodes"),Decoded>0&&Decoded==Images.Num()); }
 const FString Report=FString::Printf(TEXT("Metric\tCount\nOccurrences\t%d\nFixedFeats\t%d\nMatchedFixedFeats\t%d\nMatchedOrigins\t%d\nMissingSource\t%d\nMissingTargets\t%d\nUniqueImages\t%d\nDecodedImages\t%d\n"),Occurrences,Fixed,Matched,OriginLinks,Omitted,Missing,Images.Num(),Decoded);
 const FString Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/OriginAudit"));IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write link audit"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("links.tsv"))));AddInfo(Report);
 const auto Failed=Session->LoadSelection(Root,NS,false,FPaths::Combine(Root,TEXT("does-not-exist"))).Status;
 CollectGarbage(RF_NoFlags);
 TestTrue(TEXT("Option failure preserves both catalogs through GC"),Failed==EDnd5eJsonReadStatus::Failure&&Changes==1&&Session->GetCatalog()==Catalog&&Session->GetOptionCatalog()==Options&&Session->GetRecordCount()==536);
 const auto Plain=Session->LoadSelection(Root,NS,false).Status;
 TestTrue(TEXT("Standalone load skips options and supplementary files"),Plain==EDnd5eJsonReadStatus::Success&&Changes==2&&!Session->GetOptionCatalog()&&Session->GetRecordCount()==536);
 return !HasAnyErrors();
}
#endif
