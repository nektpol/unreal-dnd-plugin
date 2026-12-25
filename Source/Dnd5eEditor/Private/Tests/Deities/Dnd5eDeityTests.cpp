// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eDeityFixtures.h"
#include "Deities/Dnd5eDeityLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeityReaderTest,"Dnd5e.Deities.Reader.PantheonsAndCopies",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeityReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eDeityFixtures;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("deity-test");
 TStrongObjectPtr<UDnd5eDeityCatalogObject> Catalog(NewObject<UDnd5eDeityCatalogObject>());
 const auto Result=UDnd5eJsonDeityLibrary::BuildCatalog(Catalog.Get(),{Copies(),Primary()});
 if (!TestTrue(TEXT("Forward copy chain"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==5&&Catalog->GetRecordCount()==5)) { return false; }
 const auto& End=Result.Records[0];const auto& Extended=Result.Records[1];const auto& Sun=Result.Records[2];
 const auto& Moon=Result.Records[3];const auto& New=Result.Records[4];
 TestTrue(TEXT("IDs include pantheon and source"),Sun.Header.RecordId!=Moon.Header.RecordId&&Sun.Header.RecordId!=Extended.Header.RecordId&&
  Sun.Header.RecordId.SourceKey==TEXT("dnd5e:deity:v1:miri|sun|syn")&&UDnd5eDeityLibrary::GetPantheon(Moon.Identity)==TEXT("Moon"));
 TestTrue(TEXT("Copies inherit facts but keep publication context"),End.Header.Provenance.Num()==3&&Extended.Header.Provenance.Num()==2&&
  Extended.Header.Provenance[0].Page.Number==9&&Extended.Header.Provenance[0].Memberships.IsEmpty()&&End.Header.Provenance[2].RelativeFilePath==TEXT("deities.json")&&
  End.Title==TEXT("The Guide")&&End.Domains==Sun.Domains&&End.SymbolImage.Kind.IsValid()&&End.Header.Aliases.Contains(TEXT("Daybreak"))&&
  Dnd5eBrowserText::FormatDescription(End.Description).ToString()==TEXT("New account.")&&!End.ExtensionOf.Category.IsValid());
 TestTrue(TEXT("Explicit false overrides true"),End.Piety==EDnd5eDataAvailability::Absent&&Sun.Piety==EDnd5eDataAvailability::Present&&Moon.Piety==EDnd5eDataAvailability::Unknown);
 TestTrue(TEXT("Alignment tags compose"),Sun.Alignment.HasTagExact(Dnd5e::Alignment::Neutral)&&Sun.Alignment.HasTagExact(Dnd5e::Alignment::Good)&&
  Moon.Alignment.Num()==1&&Moon.Alignment.HasTagExact(Dnd5e::Alignment::Neutral));
 TestTrue(TEXT("Aliases, formatted symbol and citations"),Sun.ReprintAlias==TEXT("First Ray")&&Sun.AdditionalSources.Num()==1&&
  Dnd5eBrowserText::FormatInlines(Sun.Symbol)==TEXT("A bronze lantern")&&Sun.Symbol.Num()==3);
 const auto Related=Catalog->FindRelatedPrintings(Sun.Header.RecordId);
 TestTrue(TEXT("Print key uses alias independently of identity"),Related.Num()==1&&Related[0]==New.Header.RecordId);
 TestTrue(TEXT("Unknown fields retained"),Moon.PreservedFields.Num()==1&&Moon.PreservedFields[0].Metadata.JsonPointer==TEXT("/deity/1/extra")&&
  Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==TEXT("Dnd5e.Deities.PreservedDeclaration");}));
 TArray<FDnd5eRecordId> Candidates;FDnd5eDeityRecord Out;
 const auto Select=[&](const TCHAR* Name,const TCHAR* Pantheon,const TCHAR* Source)
 { return Catalog->MatchSelector(NS,UDnd5eDeityLibrary::MakeDeitySelector(Name,Pantheon,Source),Candidates); };
 TestTrue(TEXT("Exact lookup"),Select(TEXT(" miri "),TEXT("SUN"),TEXT("syn"))==Match::Matched&&Candidates.Num()==1&&Candidates[0]==Sun.Header.RecordId);
 TestTrue(TEXT("Ambiguous without pantheon"),Select(TEXT("Miri"),TEXT(""),TEXT("SYN"))==Match::Ambiguous&&Candidates.Num()==2);
 TestTrue(TEXT("One match within explicit source"),Select(TEXT("Miri"),TEXT(""),TEXT("EXT"))==Match::Matched&&Candidates.Num()==1);
 TestTrue(TEXT("Missing source stays explicit"),Select(TEXT("Miri"),TEXT("Moon"),TEXT(""))==Match::MissingSource&&Candidates.Num()==1);
 TestTrue(TEXT("Display names do not override identity"),Select(TEXT("Daybreak"),TEXT("Sun"),TEXT("SYN"))==Match::NoMatch&&Candidates.IsEmpty());
 TestTrue(TEXT("Scope isolation"),Catalog->QueryIds(TEXT("other")).IsEmpty()&&Catalog->QueryIds(NS).Num()==5);
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Nested references"),UDnd5eDeityLibrary::CollectDeityReferences(Sun,Links,Issues)&&Links.Num()==2)) { return false; }
 TestTrue(TEXT("Pantheon target resolves"),Catalog->ResolveReference(NS,Links[0].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Moon.Header.RecordId);
 auto Bad=Links[0].Reference;Bad.TargetSelector=Sun.Identity;
 TestTrue(TEXT("Conflicting qualifier rejected"),Catalog->ResolveReference(NS,Bad,Out,Candidates)==Match::InvalidInput&&Candidates.IsEmpty()&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Reward stays separate"),Catalog->ResolveReference(NS,Links[1].Reference,Out,Candidates)==Match::UnsupportedCategory);
 TestTrue(TEXT("Both parent links retained"),UDnd5eDeityLibrary::CollectDeityReferences(Extended,Links,Issues)&&Links.Num()==2&&
  Links[0].ContentPath==TEXT("/CopySource")&&Links[1].ContentPath==TEXT("/ExtensionOf")&&Links[0].Reference.TargetRecordId==Sun.Header.RecordId);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeityFailureTest,"Dnd5e.Deities.Reader.AtomicFailures",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeityFailureTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eDeityFixtures;
 TStrongObjectPtr<UDnd5eDeityCatalogObject> Catalog(NewObject<UDnd5eDeityCatalogObject>());
 const auto Good=UDnd5eJsonDeityLibrary::BuildCatalog(Catalog.Get(),{Primary(),Copies()});
 if (!TestTrue(TEXT("Fixture loads"),Good.Records.Num()==5)) { return false; }
 const auto Reject=[&](int32 File,const TCHAR* Before,const TCHAR* After,const TCHAR* Path)
 {
  TArray<FDnd5eJsonDocument> Documents={Primary(),Copies()};auto& Bad=Documents[File];
  Bad.JsonText.ReplaceInline(Before,After,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonDeityLibrary::BuildCatalog(Catalog.Get(),Documents);
  TestTrue(Path,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==Bad.Context.RelativeFilePath&&D.JsonPointer.StartsWith(Path);}));
 };
 Reject(0,TEXT("\"pantheon\":\"Moon\""),TEXT("\"pantheon\":\"sun\""),TEXT("/deity/1"));
 Reject(0,TEXT("\"pantheon\":\"Sun\""),TEXT("\"pantheon\":\"\""),TEXT("/deity/0/pantheon"));
 Reject(0,TEXT("\"N\",\"G\""),TEXT("\"C\",\"L\""),TEXT("/deity/0/alignment"));
 Reject(0,TEXT("\"Light\",\"Life\""),TEXT("7"),TEXT("/deity/0/domains/0"));
 Reject(0,TEXT("\"piety\":true"),TEXT("\"piety\":1"),TEXT("/deity/0/piety"));
 Reject(0,TEXT("\"image\""),TEXT("\"section\""),TEXT("/deity/0/symbolImg"));
 Reject(1,TEXT("Miri|Sun|SYN"),TEXT("Miri|Sun"),TEXT("/deity/1/customExtensionOf"));
 Reject(1,TEXT("\"source\":\"SYN\""),TEXT("\"source\":\"NOPE\""),TEXT("/deity/1/_copy"));
 Reject(1,TEXT("\"source\":\"SYN\""),TEXT("\"source\":\"EXT\""),TEXT("/deity/1/_copy"));
 Reject(1,TEXT("\"source\":\"SYN\""),TEXT("\"source\":\"SYN\",\"_mod\":{}"),TEXT("/deity/1/_copy"));
 auto Records=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Records[0].Identity.Qualifier.Reset();
 TestFalse(TEXT("Requires pantheon"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].Alignment.AddTag(Dnd5e::Alignment::Chaotic);
 TestFalse(TEXT("Conflicting alignment"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].CopySource=Records[3].Identity;
 TestFalse(TEXT("Runtime cycle"),Catalog->ReplaceRecords(Records,Issues));
 TestTrue(TEXT("Failed publication preserves both indexes"),Catalog->GetRecordCount()==5&&Catalog->FindRelatedPrintings(Good.Records[0].Header.RecordId).Num()==1);
 return !HasAnyErrors();
}
#endif
