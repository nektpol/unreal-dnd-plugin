// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Readers/Spells/Dnd5eJsonSpellReader.h"
#include "Readers/Items/Dnd5eJsonItemReader.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureReader.h"
#include "Dnd5eTags.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace
{
 FDnd5eJsonDocument Primary()
 {
  FDnd5eJsonDocument D; D.Context.DatasetNamespace = TEXT("rules-test"); D.Context.RelativeFilePath = TEXT("definitions.json");
  D.JsonText = TEXT(R"json({
   "condition":[{"name":"Invented Daze","source":"SYN","page":1,"srd":false,"hasFluffImages":true,"entries":["See {@action Invented Observe|SYN}."],"reprintedAs":["Invented Daze|SYN2"]},
    {"name":"Invented Daze","source":"SYN2","entries":["Revised condition."]}],
   "disease":[{"name":"Invented Fever","source":"SYN","type":"Magical Contagion","entries":["Disease details."]}],
   "status":[{"name":"Invented Worn","source":"SYN","entries":["Status details."]}],
   "action":[{"name":"Invented Study","source":"SYN","time":[{"number":1,"unit":"action"},"Free"],"seeAlsoAction":["Invented Observe|SYN"],"fromVariant":"Invented Variant|SYN","entries":["Study details."]},
    {"name":"Invented Observe","source":"SYN","reprintedAs":[{"uid":"Invented Replacement|SYN2","tag":"variantrule"}],"entries":["Observe details."]}],
   "skill":[{"name":"Invented Discern","source":"SYN","ability":"wis","entries":["Skill details."]}],
   "sense":[{"name":"Invented Nearsight","source":"SYN","entries":["Sense details."]}],
   "language":[{"name":"Invented Tongue","source":"SYN","type":"exotic","script":"Invented Signs","origin":"An {@language Invented Tongue|SYN} origin.",
    "typicalSpeakers":["{@creature Invented Keeper|SYN}"],"dialects":["Invented Dialect"],"fonts":["fonts/test.ttf"],
    "otherSources":[{"source":"SYN2","page":"A1"}],"entries":["Language details."]}],
   "languageScript":[{"name":"Invented Signs","source":"SYN","fonts":["fonts/signs.otf"]}]
  })json"); return D;
 }
 FDnd5eJsonDocument Supplement()
 {
  FDnd5eJsonDocument D; D.Context.DatasetNamespace = TEXT("rules-test"); D.Context.RelativeFilePath = TEXT("fluff.json");
  D.JsonText = TEXT(R"json({"conditionFluff":[{"name":"Invented Daze","source":"SYN","images":[{"type":"image","href":{"type":"internal","path":"test/image.webp"},"altText":"Invented artwork"}]}],
   "languageFluff":[{"name":"Invented Tongue","source":"SYN","entries":["An invented cultural note."]}]})json"); return D;
 }
 FDnd5eRecordSelector Selector(FGameplayTag Category, const TCHAR* Name, const TCHAR* Source = TEXT("SYN"))
 {
  FDnd5eRecordSelector S; S.Category = Category; S.Name = Name; S.bHasSource = Source && *Source; if (S.bHasSource) { S.SourceId = Source; } return S;
 }
 FDnd5eRecordId Id(FGameplayTag Category, const TCHAR* Name, const TCHAR* Source = TEXT("SYN"))
 { FDnd5eRecordId Out; Dnd5e::Rules::TryMakeId(TEXT("rules-test"), Category, Name, Source, Out); return Out; }
 bool GetReference(const TArray<FDnd5eContentBlock>& Blocks, FDnd5eReferenceContent& Reference)
 {
  FDnd5eParagraphContent Paragraph;
  if (Blocks.IsEmpty() || !UDnd5eContentLibrary::TryGetParagraph(Blocks[0], Paragraph)) { return false; }
  for (const auto& Inline : Paragraph.Inlines) { if (UDnd5eContentLibrary::TryGetReference(Inline, Reference)) { return true; } }
  return false;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRuleDefinitionReadTest, "Dnd5e.Rules.ReadAndCatalog", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eRuleDefinitionReadTest::RunTest(const FString& Parameters)
{
 const TCHAR* StatusNames[] = {TEXT("NotAttempted"), TEXT("Matched"), TEXT("MissingSource"), TEXT("Ambiguous"), TEXT("NoMatch"), TEXT("InvalidInput"), TEXT("UnsupportedCategory")};
 for (int32 Index = 0; Index < UE_ARRAY_COUNT(StatusNames); ++Index)
 { TestEqual(TEXT("Rule match statuses retain their serialized ordinal"), StaticEnum<EDnd5eRuleDefinitionMatchStatus>()->GetNameStringByValue(Index), FString(StatusNames[Index])); }
 const FDnd5eJsonRuleDefinitionLoadRequest Defaults;
 TestTrue(TEXT("The default selection covers the five primary rule files"), Defaults.Files == TArray<FString>{TEXT("conditionsdiseases.json"), TEXT("actions.json"), TEXT("skills.json"), TEXT("senses.json"), TEXT("languages.json")});
 const auto Result = FDnd5eJsonRuleDefinitionReader::ReadDocuments({Supplement(), Primary()});
 if (!TestTrue(TEXT("The complete fixture reads with supplements before primaries"), Result.Status == EDnd5eJsonReadStatus::Success))
 { for (const auto& D : Result.Diagnostics) { AddError(D.JsonPointer + TEXT(" ") + D.Message); } return false; }
 TestEqual(TEXT("All eight categories are read"), Result.Definitions.Num(), 10);
 TestEqual(TEXT("Both exact supplements attach"), Result.AttachedSupplements, 2);
 FDnd5eRuleDefinitionCatalog Catalog; TArray<FDnd5eDiagnostic> Diagnostics;
 if (!TestTrue(TEXT("Catalog accepts the records"), Catalog.ReplaceDefinitions(Result.Definitions, Diagnostics))) { return false; }
 FDnd5eRuleDefinition Out;
 TestTrue(TEXT("Condition identity has deterministic copy-out"), Catalog.TryGetDefinition(Id(Dnd5e::Category::Condition, TEXT("Invented Daze")), Out));
 TestTrue(TEXT("Membership false, provenance, reprint and images survive"),
  Out.Header.Provenance[0].Memberships[0].Inclusion == EDnd5eSourceInclusion::Excluded && Out.Header.Provenance.Num() == 2 &&
  Out.Header.Provenance[0].JsonPointer == TEXT("/condition/0") && Out.SupplementaryImagesHint == EDnd5eDataAvailability::Present && Out.Relationships[0].bHasTargetRecord &&
  Out.Relationships[0].TargetRecordId == Id(Dnd5e::Category::Condition, TEXT("Invented Daze"), TEXT("SYN2")) && Out.SupplementaryContent.Images.Num() == 1);
 Out.Header.DisplayName = TEXT("Changed copy");
 Catalog.TryGetDefinition(Id(Dnd5e::Category::Action, TEXT("Invented Study")), Out);
 FDnd5eActionDefinitionDetails Action;
 TestTrue(TEXT("Numeric and special timing alternatives retain order"),
  UDnd5eRuleDefinitionLibrary::TryGetActionDefinitionDetails(Out, Action) && Action.bHasTiming && Action.Times.Num() == 2 &&
  Action.Times[0].Time.Unit == Dnd5e::Activation::Time::Action && Action.Times[0].Time.Quantity == 1 && Action.Times[1].Special == TEXT("Free") &&
  Action.RelatedActions.Num() == 1 && Action.VariantRule.Category == Dnd5e::Category::Rule);
 Catalog.TryGetDefinition(Id(Dnd5e::Category::Action, TEXT("Invented Observe")), Out);
 TestTrue(TEXT("Cross-domain reprint objects retain typed selectors"), Out.ReprintSelectors.Num() == 1 && Out.ReprintSelectors[0].Category == Dnd5e::Category::Rule && Out.Relationships[0].bHasTargetRecord &&
  Out.Relationships[0].TargetRecordId == Id(Dnd5e::Category::Rule, TEXT("Invented Replacement"), TEXT("SYN2")));
 TestTrue(TEXT("Absent action timing stays unspecified"), UDnd5eRuleDefinitionLibrary::TryGetActionDefinitionDetails(Out, Action) && !Action.bHasTiming && Action.Times.IsEmpty());
 Catalog.TryGetDefinition(Id(Dnd5e::Category::Disease, TEXT("Invented Fever")), Out);
 FDnd5eDiseaseDefinitionDetails Disease;
 TestTrue(TEXT("Disease classifications retain source terminology"), UDnd5eRuleDefinitionLibrary::TryGetDiseaseDefinitionDetails(Out, Disease) && Disease.Type == TEXT("Magical Contagion"));
 Catalog.TryGetDefinition(Id(Dnd5e::Category::LanguageScript, TEXT("Invented Signs")), Out);
 FDnd5eLanguageScriptDefinitionDetails Script;
 TestTrue(TEXT("Language scripts expose dataset-relative font references"), UDnd5eRuleDefinitionLibrary::TryGetLanguageScriptDefinitionDetails(Out, Script) && Script.Fonts.Num() == 1 && Script.Fonts[0].RelativePath == TEXT("fonts/signs.otf"));
 Catalog.TryGetDefinition(Id(Dnd5e::Category::Skill, TEXT("Invented Discern")), Out);
 FDnd5eSkillDefinitionDetails Skill;
 TestTrue(TEXT("Skill uses the shared ability tag"), UDnd5eRuleDefinitionLibrary::TryGetSkillDefinitionDetails(Out, Skill) && Skill.Ability == Dnd5e::Ability::Wisdom);
 TestTrue(TEXT("Wrong-category detail extraction clears output"), !UDnd5eRuleDefinitionLibrary::TryGetActionDefinitionDetails(Out, Action) && Action.Times.IsEmpty());
 Catalog.TryGetDefinition(Id(Dnd5e::Category::Language, TEXT("Invented Tongue")), Out);
 FDnd5eLanguageDefinitionDetails Language;
 TestTrue(TEXT("Language metadata and Content are typed"), UDnd5eRuleDefinitionLibrary::TryGetLanguageDefinitionDetails(Out, Language) &&
  Language.Type == TEXT("exotic") && Language.ScriptSelector.Category == Dnd5e::Category::LanguageScript &&
  !Language.ScriptSelector.bHasSource && Language.Dialects.Num() == 1 && Language.Fonts.Num() == 1 &&
  Language.TypicalSpeakers.Num() == 1 && Out.OtherSources.Num() == 1 && Out.OtherSources[0].Page.Text == TEXT("A1"));
 TestTrue(TEXT("Definition Content validates through the generic validator"), UDnd5eContentValidationLibrary::ValidateContent(Out.Header.RecordId, Out.Description).bValid);
 TArray<FDnd5eRecordId> Candidates;
 auto S = Selector(Dnd5e::Category::Condition, TEXT("  INVENTED DAZE  "), TEXT("syn"));
 TestTrue(TEXT("Explicit matching is case-insensitive for names and publications"), Catalog.MatchSelector(TEXT("rules-test"), S, Candidates) == EDnd5eRuleDefinitionMatchStatus::Matched && Candidates.Num() == 1);
 S.bHasSource = false;
 TestTrue(TEXT("Omitted source returns candidates without selecting an edition"), Catalog.MatchSelector(TEXT("rules-test"), S, Candidates) == EDnd5eRuleDefinitionMatchStatus::MissingSource && Candidates.Num() == 2);
 TestTrue(TEXT("Dataset namespaces are exact"), Catalog.MatchSelector(TEXT("RULES-TEST"), Selector(Dnd5e::Category::Condition, TEXT("Invented Daze")), Candidates) == EDnd5eRuleDefinitionMatchStatus::NoMatch);
 FDnd5eReferenceContent Reference; Reference.bHasTargetSelector = true; Reference.TargetSelector = S;
 TestTrue(TEXT("Unresolved copy-out clears a previous record"), Catalog.ResolveReference(TEXT("rules-test"), Reference, Out, Candidates) == EDnd5eRuleDefinitionMatchStatus::MissingSource && Out.Header.DisplayName.IsEmpty());
 Reference.TargetSelector = Selector(Dnd5e::Category::Condition, TEXT("Invented Daze"));
 TestTrue(TEXT("Existing selector-only references also resolve"), Catalog.ResolveReference(TEXT("rules-test"), Reference, Out, Candidates) == EDnd5eRuleDefinitionMatchStatus::Matched);
 Reference.bHasTargetRecordId = true; Reference.TargetRecordId = Id(Dnd5e::Category::Condition, TEXT("Invented Daze"), TEXT("SYN2"));
 TestTrue(TEXT("Conflicting target and selector cannot resolve"), Catalog.ResolveReference(TEXT("rules-test"), Reference, Out, Candidates) == EDnd5eRuleDefinitionMatchStatus::InvalidInput && Out.Header.DisplayName.IsEmpty());
 auto Bad = Result.Definitions; Bad.Add(Result.Definitions[0]);
 TestTrue(TEXT("Duplicate replacement is atomic"), !Catalog.ReplaceDefinitions(Bad, Diagnostics) && Catalog.GetDefinitionCount() == 10);
 Bad = Result.Definitions; Bad[0].Details = FInstancedStruct::Make<FDnd5eSkillDefinitionDetails>();
 TestTrue(TEXT("Mismatched category details are rejected"), !Catalog.ReplaceDefinitions(Bad, Diagnostics) && Catalog.GetDefinitionCount() == 10);
 TestTrue(TEXT("Explicit empty replacement clears"), Catalog.ReplaceDefinitions({}, Diagnostics) && Catalog.GetDefinitionCount() == 0);
 return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eRuleDefinitionRejectionTest, "Dnd5e.Rules.Reject", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FDnd5eRuleDefinitionRejectionTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
 for (const TCHAR* Case : {TEXT("Ability"), TEXT("AbilityCase"), TEXT("TimingType"), TEXT("TimingEmpty"), TEXT("TimingZero"), TEXT("FontTraversal"), TEXT("MalformedSource"), TEXT("WrongRoot"), TEXT("DuplicateId"), TEXT("DuplicateSupplement"), TEXT("MalformedLaterDocument"), TEXT("UnknownEnvelope"), TEXT("LongIdentity"), TEXT("CopyAssembly")})
 { Names.Add(Case); Commands.Add(Case); }
}
bool FDnd5eRuleDefinitionRejectionTest::RunTest(const FString& Parameters)
{
 auto D = Primary(); TArray<FDnd5eJsonDocument> Documents;
 if (Parameters == TEXT("Ability")) { D.JsonText = D.JsonText.Replace(TEXT("\"ability\":\"wis\""), TEXT("\"ability\":\"unknown\"")); }
 else if (Parameters == TEXT("AbilityCase")) { D.JsonText = D.JsonText.Replace(TEXT("\"ability\":\"wis\""), TEXT("\"ability\":\"WIS\"")); }
 else if (Parameters == TEXT("TimingType")) { D.JsonText = D.JsonText.Replace(TEXT("\"unit\":\"action\""), TEXT("\"unit\":\"unknown\"")); }
 else if (Parameters == TEXT("TimingEmpty")) { D.JsonText = D.JsonText.Replace(TEXT("[{\"number\":1,\"unit\":\"action\"},\"Free\"]"), TEXT("[]")); }
 else if (Parameters == TEXT("TimingZero")) { D.JsonText = D.JsonText.Replace(TEXT("\"number\":1"), TEXT("\"number\":0")); }
 else if (Parameters == TEXT("FontTraversal")) { D.JsonText = D.JsonText.Replace(TEXT("fonts/test.ttf"), TEXT("../outside.ttf")); }
 else if (Parameters == TEXT("MalformedSource")) { D.JsonText = D.JsonText.Replace(TEXT("\"source\":\"SYN\""), TEXT("\"source\":0")); }
 else if (Parameters == TEXT("WrongRoot")) { D.JsonText = TEXT("{\"unsupported\":[]}"); }
 else if (Parameters == TEXT("UnknownEnvelope")) { D.JsonText = TEXT("{\"condition\":[],\"unknown\":[]}"); }
 else if (Parameters == TEXT("LongIdentity")) { D.JsonText = D.JsonText.Replace(TEXT("Invented Daze"), *FString::ChrN(1025, TEXT('x'))); }
 else if (Parameters == TEXT("CopyAssembly")) { D.JsonText = D.JsonText.Replace(TEXT("\"type\":\"Magical Contagion\""), TEXT("\"type\":\"Magical Contagion\",\"_copy\":{}")); }
 else if (Parameters == TEXT("DuplicateId")) { Documents.Add(D); }
 else if (Parameters == TEXT("DuplicateSupplement")) { Documents.Add(Supplement()); Documents.Add(Supplement()); }
 else if (Parameters == TEXT("MalformedLaterDocument")) { Documents.Add(D); D.JsonText = TEXT("{\"condition\":[null]}"); }
 Documents.Add(D);
 const auto Result = FDnd5eJsonRuleDefinitionReader::ReadDocuments(Documents);
 TestTrue(TEXT("Malformed input fails atomically with diagnostics"), Result.Status == EDnd5eJsonReadStatus::Failure && Result.Definitions.IsEmpty() &&
  !Result.Diagnostics.IsEmpty() && Result.AttachedSupplements == 0);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRuleDefinitionLoaderTest, "Dnd5e.Rules.LoaderAndBlueprint", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eRuleDefinitionLoaderTest::RunTest(const FString& Parameters)
{
 const TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Catalog(NewObject<UDnd5eRuleDefinitionCatalogObject>());
 for (const TCHAR* Function : {TEXT("ReplaceDefinitions"), TEXT("TryGetDefinition"), TEXT("QueryIds"), TEXT("MatchSelector"), TEXT("ResolveReference")})
 {
  const UFunction* Fn = Catalog->FindFunction(FName(Function));
  TestTrue(TEXT("Catalog operations are callable from Blueprint"), Fn && Fn->HasAnyFunctionFlags(FUNC_BlueprintCallable));
 }
 const FString Root = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/Rules"), FGuid::NewGuid().ToString(EGuidFormats::Digits)));
 IFileManager::Get().MakeDirectory(*Root, true);
 ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root, false, true); };
 FFileHelper::SaveStringToFile(Primary().JsonText, *FPaths::Combine(Root, TEXT("primary.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FFileHelper::SaveStringToFile(Supplement().JsonText, *FPaths::Combine(Root, TEXT("fluff.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FDnd5eJsonRuleDefinitionLoadRequest Request; Request.DatasetRoot = Root; Request.DatasetNamespace = TEXT("rules-test"); Request.Files = {TEXT("primary.json"), TEXT("fluff.json")};
 auto Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Catalog.Get(), Request);
 if (!TestTrue(TEXT("Explicit local files load"), Result.Status == EDnd5eJsonReadStatus::Success && Catalog->GetDefinitionCount() == 10))
 { for (const auto& D : Result.Diagnostics) { AddError(D.JsonPointer + TEXT(" ") + D.Message); } return false; }
 FDnd5eRuleDefinition Record;
 TestTrue(TEXT("Native copy-out retrieves a Blueprint-facing catalog record"), Catalog->TryGetDefinition(Id(Dnd5e::Category::Skill, TEXT("Invented Discern")), Record));
 // Actual reflected invocation, with initialized parameter storage and independent copy-out.
 UFunction* Get = Catalog->FindFunction(TEXT("TryGetDefinition"));
 if (!TestNotNull(TEXT("Reflected retrieval exists"), Get)) { return false; }
 FStructOnScope Frame(Get);
 auto* IdField = FindFProperty<FStructProperty>(Get, TEXT("Id"));
 *IdField->ContainerPtrToValuePtr<FDnd5eRecordId>(Frame.GetStructMemory()) = Id(Dnd5e::Category::Skill, TEXT("Invented Discern"));
 Catalog->ProcessEvent(Get, Frame.GetStructMemory());
 TestTrue(TEXT("Blueprint invocation returns the expected typed record"),
  FindFProperty<FBoolProperty>(Get, TEXT("ReturnValue"))->GetPropertyValue_InContainer(Frame.GetStructMemory()) &&
  FindFProperty<FStructProperty>(Get, TEXT("Out"))->ContainerPtrToValuePtr<FDnd5eRuleDefinition>(Frame.GetStructMemory())->Header.DisplayName == TEXT("Invented Discern"));
 Request.Files.Add(TEXT("missing.json")); Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Catalog.Get(), Request);
 TestTrue(TEXT("Missing later file preserves the active catalog"), Result.Status == EDnd5eJsonReadStatus::Failure && Result.Definitions.IsEmpty() && Catalog->GetDefinitionCount() == 10);
 Request.Files = {TEXT("../outside.json")}; Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Catalog.Get(), Request);
 TestTrue(TEXT("Traversal cannot replace the catalog"), Result.Status == EDnd5eJsonReadStatus::Failure && Catalog->GetDefinitionCount() == 10);
 Request.Files = {TEXT("primary.json"), TEXT("./primary.json")}; Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Catalog.Get(), Request);
 TestTrue(TEXT("Duplicate selected files are rejected"), Result.Status == EDnd5eJsonReadStatus::Failure && Catalog->GetDefinitionCount() == 10);
 auto Extension = Primary(); Extension.JsonText = Extension.JsonText.Replace(TEXT("\"type\":\"Magical Contagion\""), TEXT("\"type\":\"Magical Contagion\",\"futureExtension\":{\"value\":1}"));
 Result = FDnd5eJsonRuleDefinitionReader::Read(Extension);
 TestTrue(TEXT("Unknown fields remain recoverable with explicit diagnostics"), Result.Status == EDnd5eJsonReadStatus::Success &&
  Result.Diagnostics.ContainsByPredicate([](const auto& D) { return D.JsonPointer == TEXT("/disease/0/futureExtension"); }) &&
  Result.Definitions[2].SourceRecordJson.Contains(TEXT("futureExtension")));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRuleDefinitionDomainTest, "Dnd5e.Rules.ExistingDomainReferences", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eRuleDefinitionDomainTest::RunTest(const FString& Parameters)
{
 const auto Definitions = FDnd5eJsonRuleDefinitionReader::Read(Primary()); FDnd5eRuleDefinitionCatalog Catalog; TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Definitions install"), Catalog.ReplaceDefinitions(Definitions.Definitions, Issues))) { return false; }
 const auto Check = [this, &Catalog](const TArray<FDnd5eContentBlock>& Blocks)
 {
  FDnd5eReferenceContent Ref; FDnd5eRuleDefinition Out; TArray<FDnd5eRecordId> Candidates;
  TestTrue(TEXT("Shared references from existing domains resolve without rewriting the owner"), GetReference(Blocks, Ref) && Ref.bHasTargetRecordId &&
   Catalog.ResolveReference(TEXT("rules-test"), Ref, Out, Candidates) == EDnd5eRuleDefinitionMatchStatus::Matched && Out.Header.DisplayName == TEXT("Invented Daze"));
 };
 auto D = Primary(); D.Context.RelativeFilePath = TEXT("owners.json");
 D.JsonText = TEXT(R"json({"item":[{"name":"Invented Charm","source":"SYN","rarity":"rare","entries":["{@condition Invented Daze|SYN}"]}]})json");
 const auto Item = FDnd5eJsonItemReader::ReadAtIndex(D, 0); if (TestTrue(TEXT("Item reads"), Item.Status == EDnd5eJsonReadStatus::Success)) { Check(Item.Item.Description); }
 D.JsonText = TEXT(R"json({"monster":[{"name":"Invented Beast","source":"SYN","size":["S"],"type":"beast","trait":[{"name":"Trait","entries":["{@condition Invented Daze|SYN}"]}]}]})json");
 const auto Creature = FDnd5eJsonCreatureReader::ReadCreature(D, TEXT("Invented Beast"), TEXT("SYN"));
 if (TestTrue(TEXT("Creature reads"), Creature.Status == EDnd5eJsonReadStatus::Success)) { Check(Creature.Creature.Traits[0].Entries); }
 FDnd5eJsonSpellReadRequest Request; Request.Context = D.Context; Request.SpellIndex = 0;
 Request.JsonText = TEXT(R"json({"spell":[{"name":"Invented Glow","source":"SYN","level":0,"school":"V","time":[{"number":1,"unit":"action"}],"range":{"type":"point","distance":{"type":"self"}},"components":{"v":true},"duration":[{"type":"instant"}],"entries":["{@condition Invented Daze|SYN}"]}]})json");
 const auto Spell = FDnd5eJsonSpellReader::ReadSpell(Request); if (TestTrue(TEXT("Spell reads"), Spell.Status == EDnd5eJsonReadStatus::Success)) { Check(Spell.Spell.Description); }
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLocalRuleDefinitionTest, "Dnd5e.Rules.LocalSnapshot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eLocalRuleDefinitionTest::RunTest(const FString& Parameters)
{
 FString Root; if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eRulesRoot="), Root)) { AddInfo(TEXT("No local rules root supplied; synthetic cases cover portable behavior.")); return true; }
 const TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Catalog(NewObject<UDnd5eRuleDefinitionCatalogObject>());
 FDnd5eJsonRuleDefinitionLoadRequest Request; Request.DatasetRoot = Root; Request.DatasetNamespace = TEXT("local-rules");
 Request.Files.Add(TEXT("fluff-conditionsdiseases.json")); Request.Files.Add(TEXT("fluff-languages.json"));
 const auto Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Catalog.Get(), Request);
 if (!TestTrue(TEXT("The selected local snapshot imports"), Result.Status == EDnd5eJsonReadStatus::Success))
 { for (const auto& D : Result.Diagnostics) { if (D.Severity == EDnd5eDiagnosticSeverity::Error) { AddError(D.RelativeFilePath + TEXT(" ") + D.JsonPointer + TEXT(" ") + D.Message); } } return false; }
 const struct { FGameplayTag Category; int32 Count; } Counts[] = {
  {Dnd5e::Category::Condition,30}, {Dnd5e::Category::Disease,29}, {Dnd5e::Category::Status,5}, {Dnd5e::Category::Action,48},
  {Dnd5e::Category::Skill,36}, {Dnd5e::Category::Sense,8}, {Dnd5e::Category::Language,201}, {Dnd5e::Category::LanguageScript,6}};
 for (const auto& Count : Counts) { TestEqual(*Count.Category.ToString(), Catalog->QueryIds(TEXT("local-rules"), Count.Category, TEXT(""), TEXT("")).Num(), Count.Count); }
 TestEqual(TEXT("All source rows imported"), Result.Definitions.Num(), 363);
 TestEqual(TEXT("All selected supplements attached"), Result.AttachedSupplements, 39);
 TestEqual(TEXT("No unmatched supplements"), Result.UnmatchedSupplements, 0);
 for (const auto& D : Result.Diagnostics) { if (D.Code == FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent"))) { AddInfo(D.RelativeFilePath + TEXT(" ") + D.JsonPointer); } }
 TestTrue(TEXT("Known snapshot descriptions have typed Content"), !Result.Diagnostics.ContainsByPredicate([](const auto& D) { return D.Code == FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent")); }));
 TestTrue(TEXT("Known snapshot fields are covered"), !Result.Diagnostics.ContainsByPredicate([](const auto& D) { return D.Code == FName(TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")); }));
 AddInfo(FString::Printf(TEXT("Rule definitions: %d records, %d attached supplements."), Result.Definitions.Num(), Result.AttachedSupplements));
 return !HasAnyErrors();
}
#endif
