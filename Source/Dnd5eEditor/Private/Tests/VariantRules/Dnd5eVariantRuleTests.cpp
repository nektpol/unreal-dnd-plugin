// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eVariantRuleFixtures.h"
#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVariantRuleReaderTest,"Dnd5e.VariantRules.Reader.PublicationsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVariantRuleReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVariantRuleFixtures;
 using Match=EDnd5eRuleDefinitionMatchStatus;
 const FString NS=TEXT("rules-test");
 TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Catalog(NewObject<UDnd5eRuleDefinitionCatalogObject>());
 const auto Result=UDnd5eJsonRuleDefinitionLibrary::BuildCatalog(Catalog.Get(),{Rules(),Actions()});
 if (!TestTrue(TEXT("Rules and actions share a catalog"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Definitions.Num()==4)) { return false; }
 const auto& R=Result.Definitions[0];const auto& Next=Result.Definitions[1];const auto& Action=Result.Definitions[3];
 FDnd5eVariantRuleDetails D;
 TestTrue(TEXT("Identity and details"),R.Header.RecordId.SourceKey==TEXT("dnd5e:rule:v1:star chart|syn")&&
  UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(R,D)&&D.RuleType==EDnd5eVariantRuleType::VariantOptional&&D.Layout==EDnd5eVariantRuleLayout::Section);
 TestTrue(TEXT("No invented type"),UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(Result.Definitions[2],D)&&
  D.RuleType==EDnd5eVariantRuleType::Unspecified&&D.Layout==EDnd5eVariantRuleLayout::Unspecified);
 TestTrue(TEXT("Independent layout"),UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(Next,D)&&D.Layout==EDnd5eVariantRuleLayout::Entries);
 TestTrue(TEXT("Extractor resets for actions"),!UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(Action,D)&&D.RuleType==EDnd5eVariantRuleType::Unspecified);
 TestTrue(TEXT("Memberships and citations"),R.Header.Provenance[0].Memberships.Num()==2&&R.AdditionalSources.Num()==1&&R.AdditionalSources[0].Page.Number==14);
 if (!TestTrue(TEXT("Structured description"),R.Description.Num()==3)) { return false; }
 const auto* P=R.Description[1].Payload.GetPtr<FDnd5eParagraphContent>();
 const auto* Link=P&&P->Inlines.Num()==3?P->Inlines[1].Payload.GetPtr<FDnd5ePageLinkContent>():nullptr;
 TestTrue(TEXT("Structured internal link retains the fragment and display"),Link&&Link->Page==TEXT("tools.html")&&Link->Fragment==TEXT("map")&&
  Link->SourceReference.Contains(TEXT("internal"))&&Dnd5eBrowserText::FormatInlines(P->Inlines)==TEXT("Use the mapper now."));
 TestTrue(TEXT("Both editions query by name"),Catalog->QueryIds(NS,Dnd5e::Category::Rule,TEXT(""),TEXT("STAR CHART")).Num()==2);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;FDnd5eRuleDefinition Out;TArray<FDnd5eRecordId> Candidates;
 if (!TestTrue(TEXT("Nested links and reprints"),UDnd5eRuleDefinitionLibrary::CollectVariantRuleReferences(R,Refs,Issues)&&Refs.Num()==4&&Issues.IsEmpty())) { return false; }
 TestTrue(TEXT("Published link"),Refs[0].ContentPath.StartsWith(TEXT("/Description/0/"))&&Refs[0].Reference.bHasTargetRecordId&&
  Catalog->ResolveReference(NS,Refs[0].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Next.Header.RecordId);
 TestTrue(TEXT("Unqualified link remains ambiguous"),Catalog->ResolveReference(NS,Refs[1].Reference,Out,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Reprints and reverse lookup"),Refs[2].ContentPath==TEXT("/ReprintSelectors/0")&&Catalog->ResolveReference(NS,Refs[2].Reference,Out,Candidates)==Match::Matched&&
  Catalog->FindPriorPrintings(Next.Header.RecordId)==TArray<FDnd5eRecordId>{R.Header.RecordId});
 TestTrue(TEXT("Hazard routed separately"),Refs[3].Reference.bHasTargetRecordId&&Refs[3].Reference.TargetRecordId.Category==Dnd5e::Category::Hazard&&
  Catalog->ResolveReference(NS,Refs[3].Reference,Out,Candidates)==Match::UnsupportedCategory);
 FDnd5eActionDefinitionDetails A;
 TestTrue(TEXT("Action resolves fromVariant"),UDnd5eRuleDefinitionLibrary::TryGetActionDefinitionDetails(Action,A)&&A.bHasVariantRule&&
  Catalog->MatchSelector(NS,A.VariantRule,Candidates)==Match::Matched&&Candidates[0]==Next.Header.RecordId);
 const auto Extra=FDnd5eJsonRuleDefinitionReader::Read(Doc(TEXT(R"json({"variantrule":[{"name":"Future","source":"SYN","ruleType":"U","future":1,"entries":["Unknown type."]}]})json")));
 TestTrue(TEXT("Explicit unknown differs from omission and future metadata survives"),Extra.Definitions.Num()==1&&
  UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(Extra.Definitions[0],D)&&D.RuleType==EDnd5eVariantRuleType::Unknown&&
  Extra.Definitions[0].SourceRecordJson.Contains(TEXT("future"))&&Extra.Diagnostics.ContainsByPredicate([](const auto& Issue)
  { return Issue.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")&&Issue.JsonPointer==TEXT("/variantrule/0/future"); }));
 TestTrue(TEXT("Wrong category clears output"),!UDnd5eRuleDefinitionLibrary::CollectVariantRuleReferences(Action,Refs,Issues)&&Refs.IsEmpty()&&!Issues.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVariantRuleValidationTest,"Dnd5e.VariantRules.Reader.ValidationAndReplacement",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVariantRuleValidationTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVariantRuleFixtures;
 TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Catalog(NewObject<UDnd5eRuleDefinitionCatalogObject>());
 const auto Good=UDnd5eJsonRuleDefinitionLibrary::BuildCatalog(Catalog.Get(),{Rules()});
 if (!TestTrue(TEXT("Baseline"),Good.Definitions.Num()==3&&Good.Definitions[0].ReprintSelectors.Num()==2)) { return false; }
 const auto Reject=[&](const TCHAR* Before,const TCHAR* After,const TCHAR* Path)
 {
  auto Bad=Rules();Bad.JsonText.ReplaceInline(Before,After,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonRuleDefinitionLibrary::BuildCatalog(Catalog.Get(),{Bad});
  TestTrue(Path,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Definitions.IsEmpty()&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==Bad.Context.RelativeFilePath&&D.JsonPointer.StartsWith(Path);}));
 };
 Reject(TEXT("\"VO\""),TEXT("\"invalid\""),TEXT("/variantrule/0/ruleType"));
 Reject(TEXT("\"VO\""),TEXT("false"),TEXT("/variantrule/0/ruleType"));
 Reject(TEXT("\"section\""),TEXT("\"row\""),TEXT("/variantrule/0/type"));
 Reject(TEXT("\"ruleType\":\"VO\""),TEXT("\"_copy\":{}"),TEXT("/variantrule/0/_copy"));
 Reject(TEXT("\"ruleType\":\"VO\""),TEXT("\"_versions\":[]"),TEXT("/variantrule/0/_versions"));
 Reject(TEXT("[\"No stars.\"]"),TEXT("[]"),TEXT("/variantrule/2/entries"));
 Reject(TEXT("\"Star chart|REV\""),TEXT("\"Star chart|SYN\""),TEXT("/variantrule/0/reprintedAs/0"));
 Reject(TEXT("\"Storm|REV\""),TEXT("\"Storm\""),TEXT("/variantrule/0/reprintedAs/1"));
 Reject(TEXT("\"hazard\""),TEXT("\"spell\""),TEXT("/variantrule/0/reprintedAs/1"));
 Reject(TEXT("\"tools.html\""),TEXT("true"),TEXT("/variantrule/0/entries/1/entries/1/href/path"));
 auto Bad=Good.Definitions;TArray<FDnd5eDiagnostic> Issues;
 Bad[0].Details.Reset();TestFalse(TEXT("Missing payload"),Catalog->ReplaceDefinitions(Bad,Issues));
 Bad=Good.Definitions;Bad[0].ReprintSelectors[0].Name=TEXT("Changed");
 TestFalse(TEXT("Inconsistent target"),Catalog->ReplaceDefinitions(Bad,Issues));
 Bad=Good.Definitions;Bad[0].Description.Reset();
 TestFalse(TEXT("Empty definition"),Catalog->ReplaceDefinitions(Bad,Issues));
 const auto Duplicate=UDnd5eJsonRuleDefinitionLibrary::BuildCatalog(Catalog.Get(),{Rules(),Rules()});
 TestTrue(TEXT("Rollback covers both indexes"),Duplicate.Status==EDnd5eJsonReadStatus::Failure&&Catalog->GetDefinitionCount()==3&&
  Catalog->FindPriorPrintings(Good.Definitions[1].Header.RecordId).Num()==1);
 TestTrue(TEXT("Empty replacement clears reverse links"),Catalog->ReplaceDefinitions({},Issues)&&Catalog->FindPriorPrintings(Good.Definitions[1].Header.RecordId).IsEmpty());
 return !HasAnyErrors();
}
#endif
