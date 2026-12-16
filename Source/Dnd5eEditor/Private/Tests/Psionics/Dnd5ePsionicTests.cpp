// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5ePsionicFixtures.h"
#include "Psionics/Dnd5ePsionicLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5ePsionicReaderTest,"Dnd5e.Psionics.Reader.ModesAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5ePsionicReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5ePsionicFixtures;
 using Kind=EDnd5ePsionicKind;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("psionic-test");
 TStrongObjectPtr<UDnd5ePsionicCatalogObject> Catalog(NewObject<UDnd5ePsionicCatalogObject>());
 const auto Result=UDnd5eJsonPsionicLibrary::BuildCatalog(Catalog.Get(),{Examples()});
 if (!TestTrue(TEXT("Both publications load"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==2)) { return false; }
 const auto& R=Result.Records[0];const auto& Talent=Result.Records[1];
 TestTrue(TEXT("Discipline identity, order, focus and origin"),R.Kind==Kind::Discipline&&R.Order==TEXT("Echo")&&R.Focus.Num()==1&&
  R.Header.RecordId.Category==Dnd5e::Category::Psionic&&R.Header.Provenance.Num()==1&&R.Header.Provenance[0].JsonPointer==TEXT("/psionic/0"));
 TestTrue(TEXT("Talent remains independent"),Talent.Kind==Kind::Talent&&Talent.Order.IsEmpty()&&Talent.Modes.IsEmpty()&&Talent.Focus.IsEmpty());
 TestTrue(TEXT("Queries keep type and namespace separate"),Catalog->QueryIds(NS,Kind::Discipline).Num()==1&&Catalog->QueryIds(NS,Kind::Talent).Num()==1&&
  Catalog->QueryIds(TEXT("other"),Kind::Unspecified).IsEmpty());
 if (!TestTrue(TEXT("Ordered modes and submodes"),R.Modes.Num()==2&&R.Modes[1].Submodes.Num()==2)) { return false; }
 const auto& First=R.Modes[0].Effect;const auto& Group=R.Modes[1];
 TestTrue(TEXT("Ranged psi cost and concentration"),First.bHasCost&&First.MinCost==1&&First.MaxCost==4&&First.bRequiresConcentration&&
  First.ConcentrationDuration.Unit==EDnd5eTimeUnit::Round&&First.ConcentrationDuration.Amount.Integer==2);
 TestTrue(TEXT("Grouping mode carries no invented cost"),!Group.Effect.bHasCost&&Group.Submodes[0].MinCost==2&&Group.Submodes[0].MaxCost==2&&
  Group.Submodes[1].Name==TEXT("Far Echo")&&Group.Submodes[1].MinCost==3);
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("References across all four locations"),UDnd5ePsionicLibrary::CollectPsionicReferences(R,Links,Issues)&&Links.Num()==5)) { return false; }
 TestTrue(TEXT("Nested locations retain field and index"),Links[2].ContentPath.StartsWith(TEXT("/Focus/0/"))&&
  Links[3].ContentPath.StartsWith(TEXT("/Modes/0/Effect/Description/0/"))&&Links[4].ContentPath.StartsWith(TEXT("/Modes/1/Submodes/0/Description/0/")));
 FDnd5ePsionic Copy;TArray<FDnd5eRecordId> Candidates;
 const auto& Ref=Links[0].Reference;
 TestTrue(TEXT("Exact ID and display text"),Ref.bHasTargetRecordId&&Ref.TargetRecordId==Talent.Header.RecordId&&
  Dnd5eBrowserText::FormatDescription(R.Description).ToString().Contains(TEXT("the talent"))&&
  Catalog->ResolveReference(NS,Ref,Copy,Candidates)==Match::Matched&&Copy.Kind==Kind::Talent);
 TestTrue(TEXT("Missing publication keeps both candidates"),Catalog->ResolveReference(NS,Links[1].Reference,Copy,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&Copy.Header.DisplayName.IsEmpty());
 auto Conflict=Ref;Conflict.TargetSelector.SourceId=TEXT("SYN");
 TestTrue(TEXT("Conflicting identity fails"),Catalog->ResolveReference(NS,Conflict,Copy,Candidates)==Match::InvalidInput&&Candidates.IsEmpty());
 TestTrue(TEXT("Cross-namespace reference fails"),Catalog->ResolveReference(TEXT("other"),Ref,Copy,Candidates)==Match::InvalidInput);
 TestTrue(TEXT("A skill is a different category"),Catalog->MatchSelector(NS,Links[2].Reference.TargetSelector,Candidates)==Match::UnsupportedCategory);
 auto Broken=R;Broken.Header.RecordId.SourceKey.Reset();
 TestTrue(TEXT("Failed traversal clears prior results"),!UDnd5ePsionicLibrary::CollectPsionicReferences(Broken,Links,Issues)&&!Issues.IsEmpty()&&Links.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5ePsionicRejectTest,"Dnd5e.Psionics.Reader.AtomicRejection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5ePsionicRejectTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5ePsionicFixtures;
 TStrongObjectPtr<UDnd5ePsionicCatalogObject> Catalog(NewObject<UDnd5ePsionicCatalogObject>());
 const auto Good=UDnd5eJsonPsionicLibrary::BuildCatalog(Catalog.Get(),{Examples()});
 if (!TestTrue(TEXT("Initial load"),Good.Records.Num()==2&&Good.Records[0].Modes.Num()==2)) { return false; }
 const auto CheckFailure=[&](const TCHAR* From,const TCHAR* To,const TCHAR* Pointer)
 {
  auto Bad=Examples();Bad.Context.RelativeFilePath=TEXT("bad.json");
  Bad.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive);
  auto Earlier=Doc(TEXT(R"json({"psionic":[{"type":"T","name":"Earlier","source":"S","entries":["Sample."]}]})json"));
  const auto Result=UDnd5eJsonPsionicLibrary::BuildCatalog(Catalog.Get(),{Earlier,Bad});
  TestTrue(Pointer,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==TEXT("bad.json")&&D.JsonPointer.StartsWith(Pointer);}));
 };
 CheckFailure(TEXT("\"type\":\"D\""),TEXT("\"type\":\"X\""),TEXT("/psionic/0/type"));
 CheckFailure(TEXT("\"type\":\"T\""),TEXT("\"type\":\"T\",\"order\":\"Other\""),TEXT("/psionic/1/order"));
 CheckFailure(TEXT("Focus on {@skill Perception}."),TEXT(" "),TEXT("/psionic/0/focus"));
 CheckFailure(TEXT("\"min\":1,\"max\":4"),TEXT("\"min\":4,\"max\":1"),TEXT("/psionic/0/modes/0/cost/max"));
 CheckFailure(TEXT("\"rnd\""),TEXT("\"unknown\""),TEXT("/psionic/0/modes/0/concentration/unit"));
 CheckFailure(TEXT("\"duration\":2"),TEXT("\"duration\":0"),TEXT("/psionic/0/modes/0/concentration/duration"));
 CheckFailure(TEXT("\"cost\":{\"min\":2,\"max\":2},"),TEXT(""),TEXT("/psionic/0/modes/1/submodes/0/cost"));
 CheckFailure(TEXT("\"name\":\"Far Echo\""),TEXT("\"name\":\"Far Echo\",\"submodes\":[]"),TEXT("/psionic/0/modes/1/submodes/1/submodes"));
 CheckFailure(TEXT("\"page\":8"),TEXT("\"_copy\":{}"),TEXT("/psionic/0/_copy"));
 TestTrue(TEXT("Duplicate ID rejected"),UDnd5eJsonPsionicLibrary::BuildCatalog(Catalog.Get(),{Examples(),Examples()}).Status==EDnd5eJsonReadStatus::Failure);
 auto Broken=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Broken[0].Modes[0].Effect.MinCost=5;
 TestFalse(TEXT("Native catalog validates costs"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[0].Modes[1].Submodes.Reset();
 TestFalse(TEXT("Parent cannot lose all submodes without a cost"),Catalog->ReplaceRecords(Broken,Issues));
 FDnd5ePsionic Copy;
 TestTrue(TEXT("All failures keep previous data"),Catalog->GetRecordCount()==2&&Catalog->TryGetRecord(Good.Records[0].Header.RecordId,Copy)&&
  Copy.Modes.Num()==2&&Copy.Modes[1].Submodes.Num()==2);
 const auto Future=FDnd5eJsonPsionicReader::ReadDocuments({Doc(TEXT(R"json({"psionic":[{"name":"Future","type":"T","source":"S","entries":["Sample."],"later":42}]})json"))});
 TestTrue(TEXT("Future record declarations remain inspectable"),Future.Records.Num()==1&&Future.Records[0].PreservedFields.Num()==1&&
  Future.Records[0].PreservedFields[0].Field==TEXT("later")&&Future.Records[0].PreservedFields[0].SourceJson==TEXT("42"));
 return !HasAnyErrors();
}
#endif
