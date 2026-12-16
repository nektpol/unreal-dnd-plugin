// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eFacilityFixtures.h"
#include "Bastions/Dnd5eFacilityLibrary.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eFacilityReaderTest,"Dnd5e.Bastions.Reader.RecordsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eFacilityReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eFacilityFixtures;
 using Kind=EDnd5eFacilityKind;
 using Term=EDnd5eOptionRequirementKind;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("bastion-test");
 TStrongObjectPtr<UDnd5eFacilityCatalogObject> Catalog(NewObject<UDnd5eFacilityCatalogObject>());
 const auto Result=UDnd5eJsonFacilityLibrary::BuildCatalog(Catalog.Get(),{Extra(),Examples()});
 if (!TestTrue(TEXT("Three facilities in primary order"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==3)) { return false; }
 const auto& R=Result.Records[0];const auto& Basic=Result.Records[1];const auto& Study=Result.Records[2];
 TestTrue(TEXT("Only the matching publication receives lore"),Result.SupplementsAttached==1&&Result.UnmatchedSupplements==1&&
  R.bHasSupplementaryContent&&R.SupplementaryContent.Entries.Num()==1&&R.Header.Provenance.Num()==2&&!Basic.bHasSupplementaryContent);
 TestTrue(TEXT("Queries keep kind and scope separate"),Catalog->QueryIds(NS,Kind::Basic).Num()==1&&Catalog->QueryIds(NS,Kind::Special).Num()==2&&
  Catalog->QueryIds(TEXT("other"),Kind::Unspecified).IsEmpty());
 TestTrue(TEXT("Basic facility has no special requirements"),Basic.Level==0&&Basic.Orders.IsEmpty()&&Basic.Hirelings.IsEmpty()&&Basic.Prerequisites.IsEmpty());
 TestTrue(TEXT("Room-dependent staffing and ordered alternatives"),R.Level==5&&R.Spaces.Num()==2&&R.Hirelings.Num()==2&&
  R.Hirelings[0].Space==EDnd5eFacilitySpace::Roomy&&R.Hirelings[0].Kind==EDnd5eHirelingCountKind::Exact&&R.Hirelings[0].Count==1&&
  R.Hirelings[1].Space==EDnd5eFacilitySpace::Vast&&R.Hirelings[1].Kind==EDnd5eHirelingCountKind::Range&&R.Hirelings[1].Count==2&&R.Hirelings[1].Maximum==4&&
  R.Orders.Num()==2&&R.Orders[0]==EDnd5eFacilityOrder::Research&&R.Orders[1]==EDnd5eFacilityOrder::Empower);
 TestTrue(TEXT("An open minimum does not imply a maximum"),Study.Hirelings.Num()==1&&Study.Hirelings[0].Kind==EDnd5eHirelingCountKind::Minimum&&
  Study.Hirelings[0].Count==2&&Study.Hirelings[0].Maximum==0&&Study.Hirelings[0].Space==EDnd5eFacilitySpace::Unspecified);
 if (!TestTrue(TEXT("Alternative groups preserve conjunctions"),R.Prerequisites.Num()==2&&R.Prerequisites[0].AllOf.Num()==2&&
  R.Prerequisites[1].AllOf.Num()==1&&Study.Prerequisites.Num()==1&&Study.Prerequisites[0].AllOf.Num()==3)) { return false; }
 const auto& Terms=R.Prerequisites[0].AllOf;
 TestTrue(TEXT("Membership and allowed focuses"),Terms.ContainsByPredicate([](const auto& Q){return Q.Kind==Term::Membership&&Q.Values.Contains(TEXT("Cloud Circle"));})&&
  Terms.ContainsByPredicate([](const auto& Q){return Q.Kind==Term::SpellcastingFocus&&!Q.bFlag&&Q.Values.Num()==2;}));
 const auto& Others=Study.Prerequisites[0].AllOf;
 const auto* Expertise=Others.FindByPredicate([](const auto& Q){return Q.Kind==Term::Expertise;});
 TestTrue(TEXT("Any skill and unrestricted focus remain distinct"),Expertise&&Expertise->ProficiencyAlternatives.Num()==1&&
  Expertise->ProficiencyAlternatives[0].AllOf.Num()==1&&Expertise->ProficiencyAlternatives[0].AllOf[0].bAny&&
  Others.ContainsByPredicate([](const auto& Q){return Q.Kind==Term::SpellcastingFocus&&Q.bFlag&&Q.Values.IsEmpty();}));
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Three inline links and two named skills"),UDnd5eFacilityLibrary::CollectFacilityReferences(R,Links,Issues)&&Links.Num()==5&&Issues.IsEmpty())) { return false; }
 TestTrue(TEXT("Skill paths kept without guessing the source"),Links[3].ContentPath==TEXT("/Prerequisites/1/AllOf/0/ProficiencyAlternatives/0/AllOf/0/Value")&&
  Links[3].Reference.TargetSelector.Category==Dnd5e::Category::Skill&&!Links[3].Reference.bHasTargetRecordId);
 TArray<FDnd5eRecordId> Candidates;FDnd5eFacility Out;
 const auto& Exact=Links[1].Reference;
 TestTrue(TEXT("Exact link finds the other publication"),Exact.bHasTargetRecordId&&Catalog->ResolveReference(NS,Exact,Out,Candidates)==Match::Matched&&
  Out.Header.RecordId==Basic.Header.RecordId&&Candidates.Num()==1);
 TestTrue(TEXT("No source only lists possibilities"),Catalog->ResolveReference(NS,Links[2].Reference,Out,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Foreign namespace"),Catalog->ResolveReference(TEXT("other"),Exact,Out,Candidates)==Match::InvalidInput&&Candidates.IsEmpty());
 auto Conflict=Exact;Conflict.TargetSelector.SourceId=TEXT("SYN");
 TestTrue(TEXT("Conflicting target evidence"),Catalog->ResolveReference(NS,Conflict,Out,Candidates)==Match::InvalidInput);
 TestTrue(TEXT("Reward cannot become a facility"),Catalog->ResolveReference(NS,Links[0].Reference,Out,Candidates)==Match::UnsupportedCategory);
 auto Invalid=R;Invalid.Identity.Name.Reset();
 TestTrue(TEXT("Invalid owner discards all output"),!UDnd5eFacilityLibrary::CollectFacilityReferences(Invalid,Links,Issues)&&Links.IsEmpty()&&!Issues.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eFacilityRejectTest,"Dnd5e.Bastions.Reader.AtomicRejection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eFacilityRejectTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eFacilityFixtures;
 TStrongObjectPtr<UDnd5eFacilityCatalogObject> Catalog(NewObject<UDnd5eFacilityCatalogObject>());
 const auto Good=UDnd5eJsonFacilityLibrary::BuildCatalog(Catalog.Get(),{Examples(),Extra()});
 if (!TestTrue(TEXT("Initial load"),Good.Records.Num()==3&&Good.Records[0].Hirelings.Num()==2)) { return false; }
 const auto CheckFailure=[&](const TCHAR* From,const TCHAR* To,const TCHAR* Pointer)
 {
  auto Bad=Examples();Bad.Context.RelativeFilePath=TEXT("bad.json");
  Bad.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonFacilityLibrary::BuildCatalog(Catalog.Get(),{Extra(),Bad});
  TestTrue(Pointer,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&Result.SupplementsAttached==0&&Result.UnmatchedSupplements==0&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==TEXT("bad.json")&&D.JsonPointer.StartsWith(Pointer);}));
 };
 CheckFailure(TEXT("\"special\""),TEXT("\"unknown\""),TEXT("/facility/0/facilityType"));
 CheckFailure(TEXT("\"level\":5,"),TEXT(""),TEXT("/facility/0/level"));
 CheckFailure(TEXT("\"basic\""),TEXT("\"basic\",\"level\":1"),TEXT("/facility/1/level"));
 CheckFailure(TEXT("\"roomy\",\"vast\""),TEXT("\"roomy\",\"roomy\""),TEXT("/facility/0/space/1"));
 CheckFailure(TEXT("\"research\""),TEXT("\"unknown\""),TEXT("/facility/0/orders/0"));
 CheckFailure(TEXT("\"exact\":1"),TEXT("\"exact\":1,\"min\":1"),TEXT("/facility/0/hirelings/0"));
 CheckFailure(TEXT("\"max\":4"),TEXT("\"max\":1"),TEXT("/facility/0/hirelings/1/max"));
 CheckFailure(TEXT("\"space\":\"vast\""),TEXT("\"space\":\"roomy\""),TEXT("/facility/0/hirelings/1/space"));
 CheckFailure(TEXT(",{\"min\":2,\"max\":4,\"space\":\"vast\"}"),TEXT(""),TEXT("/facility/0/hirelings"));
 CheckFailure(TEXT("\"skill\":true"),TEXT("\"skill\":false"),TEXT("/facility/2/prerequisite"));
 CheckFailure(TEXT("\"page\":10"),TEXT("\"_copy\":{}"),TEXT("/facility/0/_copy"));
 TestTrue(TEXT("Duplicate primary rejected"),UDnd5eJsonFacilityLibrary::BuildCatalog(Catalog.Get(),{Examples(),Examples()}).Status==EDnd5eJsonReadStatus::Failure);
 TestTrue(TEXT("Duplicate supplement rejected"),UDnd5eJsonFacilityLibrary::BuildCatalog(Catalog.Get(),{Examples(),Extra(),Extra()}).Status==EDnd5eJsonReadStatus::Failure);
 auto Broken=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Broken[0].Hirelings[1].Maximum=1;
 TestFalse(TEXT("Native catalog checks bounds"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[0].Hirelings.RemoveAt(0);
 TestFalse(TEXT("Native catalog checks space coverage"),Catalog->ReplaceRecords(Broken,Issues));
 FDnd5eFacility Copy;
 TestTrue(TEXT("Failures preserve complete prior data"),Catalog->GetRecordCount()==3&&Catalog->TryGetRecord(Good.Records[0].Header.RecordId,Copy)&&
  Copy.Hirelings.Num()==2&&Copy.Hirelings[1].Maximum==4&&Copy.bHasSupplementaryContent);
 auto Later=Examples();Later.JsonText.ReplaceInline(TEXT("\"page\":10"),TEXT("\"future\":42"));
 const auto Future=FDnd5eJsonFacilityReader::ReadDocuments({Later});
 TestTrue(TEXT("Unknown metadata remains available"),Future.Records.Num()==3&&Future.Records[0].PreservedFields.Num()==1&&
  Future.Records[0].PreservedFields[0].Field==TEXT("future")&&Future.Records[0].PreservedFields[0].SourceJson==TEXT("42"));
 return !HasAnyErrors();
}
#endif
