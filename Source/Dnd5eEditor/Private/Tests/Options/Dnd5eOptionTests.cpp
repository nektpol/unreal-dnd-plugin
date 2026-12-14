#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/FileManager.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eTags.h"
#include "Options/Dnd5eOptionLibrary.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Content/Dnd5eContentLibrary.h"
namespace
{
 FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("options.json")) { FDnd5eJsonDocument D;D.JsonText=Text;D.Context.DatasetNamespace=TEXT("option-test");D.Context.RelativeFilePath=File;return D; }
 FDnd5eJsonDocument Fixture()
 {
  return Doc(TEXT(R"json({"feat":[{"name":"Invented Focus","source":"SYN","category":"G","prerequisite":[{"level":4,"ability":[{"str":13,"dex":13},{"wis":13}],"feat":["Invented Root|SYN"]},{"spellcasting2020":true}],"ability":[{"choose":{"from":["int","wis"],"count":1,"amount":1},"max":30}],"additionalSpells":[{"ability":{"choose":["int","wis"]},"known":{"_":["invented light|SYN"]}},{"ability":"inherit","known":{"_":["invented echo|SYN"]}}],"skillProficiencies":[{"any":1}],"resist":["fire","cold"],"repeatable":false,"entries":[{"name":"Gift","entries":["Choose {@feat Invented Root|SYN}."]}],"_versions":[{"name":"Invented Focus; Echo","source":"SYN","_mod":{"entries":[{"mode":"replaceArr","replace":"Gift","items":{"name":"Gift","entries":["Echo gift."]}}]}}]},{"name":"Invented Root","source":"SYN","entries":["Root."]},{"name":"Invented Root","source":"ALT","entries":["Alternate root."]}],"optionalfeature":[{"name":"Invented Technique","source":"SYN","featureType":["EI"],"prerequisite":[{"level":{"level":2,"class":{"name":"Warlock","source":"SYN","visibleStats":true}},"spell":["invented ray#c"]}],"consumes":{"name":"Invented Point","amountMin":1,"amountMax":3},"entries":["Technique."]}],"featFluff":[{"name":"Invented Root","source":"SYN","entries":["Root lore."]},{"name":"Invented Focus","source":"SYN","_copy":{"name":"Invented Root","source":"SYN"}}]})json"));
 }
 const FDnd5eCharacterOption* Find(const FDnd5eJsonOptionReadResult& R,const FString& Name) { return R.Records.FindByPredicate([&](const auto& X){return X.Header.DisplayName==Name;}); }
 void Diagnostics(FAutomationTestBase& T,const FDnd5eJsonOptionReadResult& R) { for (const auto& D:R.Diagnostics) { if (D.Severity==EDnd5eDiagnosticSeverity::Error) { T.AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); } } }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOptionReadTest,"Dnd5e.Options.Reader.DeclarationsAndVersions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOptionReadTest::RunTest(const FString& Parameters)
{
 const auto R=FDnd5eJsonOptionReader::ReadDocuments({Fixture()});Diagnostics(*this,R);if (!TestTrue(TEXT("Synthetic data converts"),R.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 TestEqual(TEXT("Primary plus generated version records"),R.Records.Num(),5);TestEqual(TEXT("Version count"),R.VersionsGenerated,1);TestEqual(TEXT("Copied lore attaches"),R.SupplementsAttached,3);
 const auto* F=Find(R,TEXT("Invented Focus"));if (!TestNotNull(TEXT("Feat exists"),F)) { return false; }
 TestEqual(TEXT("Prerequisite outer array remains OR alternatives"),F->Prerequisites.Num(),2);TestEqual(TEXT("Fields inside alternative remain AND"),F->Prerequisites[0].AllOf.Num(),3);
 const auto* Ab=F->Prerequisites[0].AllOf.FindByPredicate([](const auto& V){return V.Kind==EDnd5eOptionRequirementKind::Ability;});
 TestTrue(TEXT("Ability alternatives retain conjunctions"),Ab&&Ab->AbilityAlternatives.Num()==2&&Ab->AbilityAlternatives[0].Minimums.Num()==2);
 TestTrue(TEXT("Ability grant choice and cap"),F->AbilityIncreases.Num()==1&&F->AbilityIncreases[0].ChooseFrom.Num()==2&&F->AbilityIncreases[0].Maximum==30);
 const auto* Resist=F->Grants.FindByPredicate([](const auto& G){return G.Field==TEXT("resist");});TestTrue(TEXT("Damage array grants all, not mutually exclusive alternatives"),Resist&&Resist->Alternatives.Num()==1&&Resist->Alternatives[0].Fixed.Num()==2);
 TestTrue(TEXT("False repeatability is present"),F->bHasRepeatable&&!F->bRepeatable);
 TestTrue(TEXT("Shared spell grants preserve choice and inherited ability"),F->AdditionalSpells.Num()==2&&F->AdditionalSpells[0].AbilityChoices.Num()==2&&F->AdditionalSpells[1].bInheritAbility);
 const auto* V=Find(R,TEXT("Invented Focus; Echo"));TestTrue(TEXT("Version preserves parent and original declaration"),V&&V->bIsGeneratedVersion&&V->VersionParent==F->Header.RecordId&&V->VersionDeclarationJson.Contains(TEXT("replaceArr"))&&V->SourceRecordJson.Contains(TEXT("Echo gift."))&&!V->SourceRecordJson.Contains(TEXT("Choose {@feat")));
 const auto* O=Find(R,TEXT("Invented Technique"));TestTrue(TEXT("Resource range and feature types"),O&&O->FeatureTypes.Contains(TEXT("EI"))&&O->bHasResourceRange&&O->ResourceMinimum==1&&O->ResourceMaximum==3);
 const auto* SpellReq=O?O->Prerequisites[0].AllOf.FindByPredicate([](const auto& Q){return Q.Kind==EDnd5eOptionRequirementKind::Spell;}):nullptr;TestTrue(TEXT("Cantrip suffix is retained separately from the spell name"),SpellReq&&SpellReq->Choices.Num()==1&&SpellReq->Choices[0].SpellSuffix==TEXT("c")&&SpellReq->Choices[0].Selector.Name==TEXT("invented ray"));
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOptionCatalogTest,"Dnd5e.Options.Catalog.ResolutionAndAtomicity",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOptionCatalogTest::RunTest(const FString& Parameters)
{
 const TStrongObjectPtr<UDnd5eOptionCatalogObject> C(NewObject<UDnd5eOptionCatalogObject>());const auto R=UDnd5eJsonOptionLibrary::BuildCatalog(C.Get(),{Fixture()});if (!TestTrue(TEXT("Catalog builds"),R.Status==EDnd5eJsonReadStatus::Success)) { Diagnostics(*this,R);return false; }
 FDnd5eRecordSelector S;S.Category=Dnd5e::Category::Feat;S.Name=TEXT("INVENTED ROOT");TArray<FDnd5eRecordId> Ids;
 TestTrue(TEXT("Omitted source does not select a publication"),C->MatchSelector(TEXT("option-test"),S,Ids)==EDnd5eOptionMatchStatus::MissingSource&&Ids.Num()==2);S.bHasSource=true;S.SourceId=TEXT("syn");
 TestTrue(TEXT("Explicit publication resolves case-insensitively"),C->MatchSelector(TEXT("option-test"),S,Ids)==EDnd5eOptionMatchStatus::Matched&&Ids.Num()==1);
 FDnd5eReferenceContent Ref;Ref.bHasTargetSelector=true;Ref.TargetSelector=S;FDnd5eCharacterOption Copy;TestTrue(TEXT("Typed Content reference resolves"),C->ResolveReference(TEXT("option-test"),Ref,Copy,Ids)==EDnd5eOptionMatchStatus::Matched&&Copy.bHasSupplementaryContent);
 Copy.Header.DisplayName=TEXT("changed");C->TryGetRecord(Ids[0],Copy);TestEqual(TEXT("Lookup copies are independent"),Copy.Header.DisplayName,FString(TEXT("Invented Root")));
 Ref.bHasTargetRecordId=true;Ref.TargetRecordId=Ids[0];Ref.TargetSelector.SourceId=TEXT("ALT");TestTrue(TEXT("Conflicting selector and ID is rejected"),C->ResolveReference(TEXT("option-test"),Ref,Copy,Ids)==EDnd5eOptionMatchStatus::InvalidInput&&Copy.Header.DisplayName.IsEmpty());
 FDnd5eGrantProgression P;P.Category=Dnd5e::Category::OptionalFeature;P.Name=TEXT("Techniques");P.FilterField=TEXT("featureType");P.Filters={TEXT("EI")};FDnd5eGrantProgressionStep Step;Step.Level=2;Step.Count=1;P.Steps.Add(Step);
 TestEqual(TEXT("Progression type filters find definitions without granting them"),C->QueryProgression(TEXT("option-test"),P).Num(),1);TestEqual(TEXT("Namespace is explicit"),C->QueryProgression(TEXT("other"),P).Num(),0);
 const auto Bad=UDnd5eJsonOptionLibrary::BuildCatalog(C.Get(),{Fixture(),Doc(TEXT("{bad"),TEXT("bad.json"))});TestTrue(TEXT("Later malformed document preserves active catalog"),Bad.Status==EDnd5eJsonReadStatus::Failure&&Bad.Records.IsEmpty()&&C->GetRecordCount()==5);
 auto Rows=R.Records;const auto Duplicate=Rows[0];Rows.Add(Duplicate);TArray<FDnd5eDiagnostic> Issues;TestTrue(TEXT("Native duplicates rejected atomically"),!C->ReplaceRecords(Rows,Issues)&&C->GetRecordCount()==5);
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOptionFailureTest,"Dnd5e.Options.Reader.RejectionAndFutureEvidence",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOptionFailureTest::RunTest(const FString& Parameters)
{
 for (const FString& Text:{FString(TEXT(R"json({"feat":[{"name":"A","source":"S","prerequisite":[{"level":21}],"entries":[]}]})json")),FString(TEXT(R"json({"feat":[{"name":"A","source":"S","ability":[{"choose":{"from":["str"],"count":2}}],"entries":[]}]})json")),FString(TEXT(R"json({"feat":[{"name":"A","source":"S","_copy":{"name":"B","source":"S"}},{"name":"B","source":"S","_copy":{"name":"A","source":"S"}}]})json")),FString(TEXT(R"json({"feat":[{"name":"A","source":"S","entries":[],"_versions":[{"name":"A","source":"S"}]}]})json"))})
 { const auto R=FDnd5eJsonOptionReader::ReadDocuments({Doc(Text)});TestTrue(TEXT("Malformed semantic input returns no partial rows"),R.Status==EDnd5eJsonReadStatus::Failure&&R.Records.IsEmpty()&&!R.Diagnostics.IsEmpty()); }
 const auto Future=FDnd5eJsonOptionReader::ReadDocuments({Doc(TEXT(R"json({"feat":[{"name":"Future","source":"S","entries":[],"futureRule":{"value":3}}]})json"))});TestTrue(TEXT("Unknown top-level declaration retains explicit evidence"),Future.Status==EDnd5eJsonReadStatus::Success&&Future.Records[0].PreservedFields.Num()==1&&!Future.Diagnostics.IsEmpty());return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOptionSnapshotTest,"Dnd5e.Options.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOptionSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eOptionsRoot="),Root)) { AddInfo(TEXT("No supplied option root; portable cases cover synthetic data."));return true; }
 const TStrongObjectPtr<UDnd5eOptionCatalogObject> C(NewObject<UDnd5eOptionCatalogObject>());const auto R=UDnd5eJsonOptionLibrary::LoadCatalog(C.Get(),Root,TEXT("option-local"),true);Diagnostics(*this,R);
 if (!TestTrue(TEXT("Complete local option snapshot imports"),R.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 TestEqual(TEXT("305 feats plus nine versions"),C->QueryIds(TEXT("option-local"),Dnd5e::Category::Feat).Num(),314);TestEqual(TEXT("Optional features"),C->QueryIds(TEXT("option-local"),Dnd5e::Category::OptionalFeature).Num(),221);TestEqual(TEXT("Authored versions generated"),R.VersionsGenerated,9);TestEqual(TEXT("All lore attaches or contributes to copied lore"),R.UnmatchedSupplements,0);
 const int32 CreationCount=C->QueryIds(TEXT("option-local"),Dnd5e::Category::CharacterOption).Num();
 TestEqual(TEXT("Character creation options"),CreationCount,44);
 TestEqual(TEXT("All supplementary rows attach"),R.SupplementsAttached,50);
 FString ArtRoot;
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eBestiaryArtworkRoot="),ArtRoot);
 TMap<FString,int32> TypeCounts;
 TSet<FString> Images;
 int32 CreationNotes=0,CreationReprints=0,CreationCitations=0,Decoded=0,Collected=0;
 int32 Preserved=0,Opaque=0,References=0,Prerequisites=0,Increases=0,SpellSets=0,Training=0,Senses=0,Reprints=0;
 for (const auto& D:R.Diagnostics) { if (D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")) { ++Opaque;AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); } }
 for (const auto& V:R.Records)
 {
  TSharedPtr<FJsonObject> Source;TestTrue(TEXT("Assembled evidence remains valid JSON"),FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(V.SourceRecordJson),Source));
  if (!Source) { continue; }
  const auto Count=[&](const TCHAR* Field) { const TArray<TSharedPtr<FJsonValue>>* A=nullptr;return Source->TryGetArrayField(Field,A)?A->Num():0; };
  TestEqual(TEXT("Every prerequisite alternative is modeled"),V.Prerequisites.Num(),Count(TEXT("prerequisite")));TestEqual(TEXT("Every ability alternative is modeled"),V.AbilityIncreases.Num(),Count(TEXT("ability")));TestEqual(TEXT("Every spell set is modeled"),V.AdditionalSpells.Num(),Count(TEXT("additionalSpells")));TestEqual(TEXT("Every reprint selector is modeled"),V.ReprintSelectors.Num(),Count(TEXT("reprintedAs")));
  TArray<FDnd5eContentReferenceOccurrence> AllRefs;TArray<FDnd5eDiagnostic> Problems;
  if (!UDnd5eOptionLibrary::CollectOptionReferences(V,AllRefs,Problems)) { AddError(TEXT("Unable to traverse ")+V.Header.DisplayName); }
  Collected+=AllRefs.Num();
  if (V.Identity.Category==Dnd5e::Category::CharacterOption)
  {
   TestEqual(TEXT("Authored types retained"),V.CreationTypes.Num(),Count(TEXT("optionType")));
   TestTrue(TEXT("Creation prose and category-specific fields"),!V.Description.IsEmpty()&&V.FeatureTypes.IsEmpty()&&V.FeatCategory.IsEmpty());
   for (const auto& Code:V.CreationTypes) { ++TypeCounts.FindOrAdd(Code); }
   for (const auto& Group:V.Prerequisites)
   {
    TestTrue(TEXT("Note stays outside the species choices"),!Group.Note.IsEmpty()&&Group.AllOf.Num()==1&&Group.AllOf[0].Kind==EDnd5eOptionRequirementKind::Species&&Group.AllOf[0].Choices.Num()==3);
    if (!Group.Note.IsEmpty()) { ++CreationNotes; }
   }
   for (const auto& Target:V.ReprintSelectors)
   {
    TestTrue(TEXT("Explicit background reprint"),Target.Category==Dnd5e::Category::Background&&Target.bHasSource);
    ++CreationReprints;
   }
   CreationCitations+=V.OtherSources.Num();
   TestTrue(TEXT("Image hints agree with the selected supplements"),(V.SupplementaryImagesHint==EDnd5eDataAvailability::Present)==!V.SupplementaryContent.Images.IsEmpty());
   for (const auto& Block:V.SupplementaryContent.Images)
   {
    FDnd5eImageContent Image;
    if (!TestTrue(TEXT("Typed creation artwork"),UDnd5eContentLibrary::TryGetImage(Block,Image)&&Image.Resource.Kind==EDnd5eMediaReferenceKind::DatasetRelative)) { continue; }
    Images.Add(Image.Resource.RelativePath);
    if (bArtwork&&TestTrue(TEXT("Local creation artwork decodes"),Dnd5eBrowserArtwork::LoadLocal(Image.Resource,ArtRoot,160).IsValid())) { ++Decoded; }
   }
  }
  Prerequisites+=V.Prerequisites.Num();Increases+=V.AbilityIncreases.Num();SpellSets+=V.AdditionalSpells.Num();Training+=V.Grants.Num();Senses+=V.Senses.Num();Reprints+=V.ReprintSelectors.Num();
  for (const auto& Set:V.AdditionalSpells) { FDnd5eAbilityGroup G;G.Abilities=Set.AbilityChoices;TestTrue(TEXT("Spell ability alternatives use existing ability identities"),G.Abilities.IsEmpty()||Dnd5e::Grants::ValidatePrimaryAbilities({G})); }
  for (const auto& Alt:V.Prerequisites) { for (const auto& Req:Alt.AllOf) { FDnd5eParagraphContent P;P.Inlines=Req.Display;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);TestTrue(TEXT("Prerequisite presentation uses valid Content"),UDnd5eContentValidationLibrary::ValidateContent(V.Header.RecordId,{B}).bValid); } }
  Preserved+=V.PreservedFields.Num();for (const auto* Blocks:{&V.Description,&V.SupplementaryContent.Entries,&V.SupplementaryContent.Images})
  { TestTrue(TEXT("Actual converted Content validates"),UDnd5eContentValidationLibrary::ValidateContent(V.Header.RecordId,*Blocks).bValid);FDnd5eSpell Proxy;Proxy.Header=V.Header;Proxy.Description=*Blocks;TArray<FDnd5eContentReferenceOccurrence> Occ;TArray<FDnd5eDiagnostic> Issues;TestTrue(TEXT("Actual Content is independently traversable"),UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Occ,Issues));References+=Occ.Num(); }
 }
  FString Report=TEXT("Metric\tCount\n")+FString::Printf(TEXT("Records\t%d\nVersions\t%d\nAttachedLore\t%d\nPrerequisiteAlternatives\t%d\nAbilityIncreaseAlternatives\t%d\nSpellSets\t%d\nGrantFields\t%d\nSenseGrants\t%d\nReprintSelectors\t%d\nContentReferences\t%d\nPreservedFields\t%d\nUnsupportedContent\t%d\n"),R.Records.Num(),R.VersionsGenerated,R.SupplementsAttached,Prerequisites,Increases,SpellSets,Training,Senses,Reprints,References,Preserved,Opaque);
 TestTrue(TEXT("All four creation types accounted for"),TypeCounts.Num()==4&&TypeCounts.FindRef(TEXT("SG"))==10&&TypeCounts.FindRef(TEXT("DG"))==8&&TypeCounts.FindRef(TEXT("CS"))==17&&TypeCounts.FindRef(TEXT("RF:B"))==9);
 TestTrue(TEXT("All creation notes, reprints and citations"),CreationNotes==2&&CreationReprints==2&&CreationCitations==2);
 TestEqual(TEXT("Distinct creation images"),Images.Num(),5);
 if (bArtwork) { TestEqual(TEXT("Every creation image decodes"),Decoded,5); }
 Report+=FString::Printf(TEXT("AllReferenceOccurrences\t%d\nCreationOptions\t%d\nCreationNotes\t%d\nCreationReprints\t%d\nCreationCitations\t%d\nCreationImages\t%d\nCreationImagesDecoded\t%d\n"),
  Collected,CreationCount,CreationNotes,CreationReprints,CreationCitations,Images.Num(),Decoded);
 const FString AuditDir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/OptionAudit"));IFileManager::Get().MakeDirectory(*AuditDir,true);TestTrue(TEXT("Write local aggregate audit"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(AuditDir,TEXT("coverage.tsv"))));
 const TStrongObjectPtr<UDnd5eClassCatalogObject> Classes(NewObject<UDnd5eClassCatalogObject>());const auto ClassRead=UDnd5eJsonClassLibrary::LoadCatalog(Classes.Get(),FPaths::Combine(Root,TEXT("class")),TEXT("option-local"),true);TestTrue(TEXT("Class snapshot also imports for cross-domain audit"),ClassRead.Status==EDnd5eJsonReadStatus::Success);
 int32 Required=0,Matched=0,MissingSource=0,Absent=0,Progressions=0;
 for (const auto& Owner:ClassRead.Records)
 {
  const auto Links=UDnd5eOptionLibrary::ReportClassReferences(C.Get(),Owner);TestTrue(TEXT("Class option reference collection succeeds"),Links.bCollected);
  for (const auto& Link:Links.Resolutions) { ++Required;Matched+=Link.Status==EDnd5eOptionMatchStatus::Matched;MissingSource+=Link.Status==EDnd5eOptionMatchStatus::MissingSource;Absent+=Link.Status==EDnd5eOptionMatchStatus::NoMatch;TestFalse(TEXT("Valid imported references do not become invalid"),Link.Status==EDnd5eOptionMatchStatus::InvalidInput); }
  for (const auto& P:Owner.GrantProgressions) { if (!Dnd5e::Options::IsCategory(P.Category)) { continue; }++Progressions;TestTrue(TEXT("Every class progression has supplied definitions"),!C->QueryProgression(TEXT("option-local"),P).IsEmpty()); }
 }
 Report+=FString::Printf(TEXT("ClassOptionReferences\t%d\nClassMatchedReferences\t%d\nClassMissingSource\t%d\nClassAbsentTargets\t%d\nClassOptionProgressions\t%d\n"),Required,Matched,MissingSource,Absent,Progressions);FFileHelper::SaveStringToFile(Report,*FPaths::Combine(AuditDir,TEXT("coverage.tsv")));AddInfo(Report);
 const TStrongObjectPtr<UDnd5eEditorClassDatasetSubsystem> Session(NewObject<UDnd5eEditorClassDatasetSubsystem>());int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto Loaded=Session->LoadSelection(FPaths::Combine(Root,TEXT("class")),TEXT("option-session"),true,Root).Status;
 TestTrue(TEXT("Class and option catalogs publish together"),Loaded==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==2536&&Session->GetOptionCatalog()&&Session->GetOptionCatalog()->GetRecordCount()==579&&Changes==1);
 auto* ActiveClass=Session->GetCatalog();auto* ActiveOptions=Session->GetOptionCatalog();CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("class")),TEXT("option-session"),true,FPaths::Combine(Root,TEXT("does-not-exist"))).Status;
 TestTrue(TEXT("Option load failure preserves both catalogs and sends no refresh"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==ActiveClass&&Session->GetOptionCatalog()==ActiveOptions&&Changes==1);
TestEqual(TEXT("No unmodeled declaration fields"),Preserved,0);TestEqual(TEXT("No unsupported source Content"),Opaque,0);AddInfo(FString::Printf(TEXT("Option records=%d, versions=%d, lore=%d, references=%d"),R.Records.Num(),R.VersionsGenerated,R.SupplementsAttached,References));return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOptionClassReferencesTest,"Dnd5e.Options.Classes.ReferencesAndChoices",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eOptionClassReferencesTest::RunTest(const FString& Parameters)
{
 const TStrongObjectPtr<UDnd5eOptionCatalogObject> C(NewObject<UDnd5eOptionCatalogObject>());const auto Read=UDnd5eJsonOptionLibrary::BuildCatalog(C.Get(),{Fixture()});if (!TestTrue(TEXT("Option fixture imports"),Read.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 const auto Classes=FDnd5eJsonClassReader::ReadDocuments({Doc(TEXT(R"json({"class":[{"name":"Invented Adept","source":"SYN","entries":["Use {@feat Invented Root|SYN} or {@feat Invented Root}."],"optionalfeatureProgression":[{"name":"Techniques","featureType":["EI"],"progression":{"2":1},"required":{"2":["Invented Technique|SYN"]}}]}]})json"))});
 if (!TestTrue(TEXT("Class fixture imports"),Classes.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 auto Report=UDnd5eOptionLibrary::ReportClassReferences(C.Get(),Classes.Records[0]);TestTrue(TEXT("Class Content and required selectors collected"),Report.bCollected&&Report.Resolutions.Num()==3);
 int32 Matched=0,Missing=0;for (const auto& R:Report.Resolutions) { Matched+=R.Status==EDnd5eOptionMatchStatus::Matched;Missing+=R.Status==EDnd5eOptionMatchStatus::MissingSource; }
 TestTrue(TEXT("Only explicit sources resolve, omitted source keeps candidates"),Matched==2&&Missing==1);const auto* F=Find(Read,TEXT("Invented Focus"));const auto Prereq=UDnd5eOptionLibrary::ReportOptionReferences(C.Get(),*F);
 TestTrue(TEXT("Feat prerequisite targets resolve as well as prose"),Prereq.bCollected&&Prereq.Resolutions.Num()==2);
 TestTrue(TEXT("Readable prerequisites preserve conjunction and alternatives"),Dnd5eOptionBrowserDetails::Prerequisites(*F).ToString().Contains(TEXT("AND"))&&Dnd5eOptionBrowserDetails::Prerequisites(*F).ToString().Contains(TEXT("OR")));
 return !HasAnyErrors();
}
#endif
