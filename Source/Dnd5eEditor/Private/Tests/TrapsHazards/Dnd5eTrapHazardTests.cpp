// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eTrapHazardFixtures.h"
#include "TrapsHazards/Dnd5eTrapHazardLibrary.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTrapHazardReaderTest,"Dnd5e.TrapsHazards.Reader.MixedPublications",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTrapHazardReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eTrapHazardFixtures;
 using Match=EDnd5eOptionMatchStatus;
 using Kind=EDnd5eTrapHazardKind;
 const FString NS=TEXT("trap-test");
 TStrongObjectPtr<UDnd5eTrapHazardCatalogObject> Catalog(NewObject<UDnd5eTrapHazardCatalogObject>());
 const auto Result=UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Supplements(),Examples()});
 if (!TestTrue(TEXT("Both categories publish together"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==4&&Catalog->GetRecordCount()==4)) { return false; }
 const auto& T=Result.Records[0];const auto& Alt=Result.Records[1];const auto& Ghost=Result.Records[2];const auto& H=Result.Records[3];
 TestTrue(TEXT("Supplement identity includes category"),Result.SupplementsAttached==2&&Result.UnmatchedSupplements==1&&
  T.Header.Provenance.Num()==2&&T.Header.Provenance[1].JsonPointer==TEXT("/trapFluff/0")&&
  H.Header.Provenance.Num()==2&&H.Header.Provenance[1].JsonPointer==TEXT("/hazardFluff/0")&&H.Header.RecordId!=T.Header.RecordId);
 TestTrue(TEXT("Tier order and threat"),T.Ratings.Num()==2&&T.Ratings[0].Tier==2&&T.Ratings[0].Threat==EDnd5eThreat::Deadly&&
  T.Ratings[1].Tier==3&&T.Ratings[1].Threat==EDnd5eThreat::Nuisance);
 TestTrue(TEXT("Mechanics remain distinct"),T.Kind==Kind::ComplexTrap&&T.Initiative==EDnd5eTrapInitiative::Counts20And10&&
  !T.InitiativeNote.IsEmpty()&&T.Trigger.Num()==1&&T.ActiveElements.Num()==1&&T.DynamicElements.Num()==1&&
  T.ConstantElements.Num()==1&&T.Countermeasures.Num()==1&&T.Effect.IsEmpty());
 TestTrue(TEXT("Zero bonus and no bonus"),Ghost.bHasHauntBonus&&Ghost.HauntBonus==0&&!Alt.bHasHauntBonus);
 TestTrue(TEXT("Special duration"),Alt.Durations.Num()==1&&Alt.Durations[0].Kind==EDnd5eDurationKind::Special&&Alt.Durations[0].Description.Num()==1);
 TestTrue(TEXT("Hazard default and citations"),H.Kind==Kind::Hazard&&H.OtherSources.Num()==1&&H.OtherSources[0].Page.Number==7);
 TestTrue(TEXT("Kind and scope filters"),Catalog->QueryIds(NS,Kind::ComplexTrap).Num()==1&&Catalog->QueryIds(TEXT("other"),Kind::Unspecified).IsEmpty());
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Reference coverage"),UDnd5eTrapHazardLibrary::CollectTrapHazardReferences(T,Links,Issues)&&Links.Num()==5&&Issues.IsEmpty())) { return false; }
 TestTrue(TEXT("Located references"),Links[2].ContentPath.StartsWith(TEXT("/InitiativeNote/"))&&
  Links[3].ContentPath.StartsWith(TEXT("/Countermeasures/"))&&Links[4].ContentPath==TEXT("/ReprintSelectors/0"));
 TArray<FDnd5eRecordId> Candidates;FDnd5eTrapHazardRecord Out;
 const auto& Exact=Links[0].Reference;
 TestTrue(TEXT("Cross-category link"),Exact.bHasTargetRecordId&&Exact.TargetRecordId==H.Header.RecordId&&
  Catalog->ResolveReference(NS,Exact,Out,Candidates)==Match::Matched&&Out.Header.RecordId==H.Header.RecordId);
 TestTrue(TEXT("Omitted publication only enumerates traps"),Catalog->ResolveReference(NS,Links[1].Reference,Out,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&!Candidates.Contains(H.Header.RecordId)&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Trap token and reprint agree"),Links[2].Reference.bHasTargetRecordId&&Links[2].Reference.TargetRecordId==Links[4].Reference.TargetRecordId&&
  Catalog->ResolveReference(NS,Links[4].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Alt.Header.RecordId);
 TestTrue(TEXT("Foreign namespace"),Catalog->ResolveReference(TEXT("other"),Exact,Out,Candidates)==Match::InvalidInput&&Candidates.IsEmpty());
 auto Conflict=Exact;Conflict.TargetSelector.Category=Dnd5e::Category::Trap;
 TestTrue(TEXT("Contradictory link"),Catalog->ResolveReference(NS,Conflict,Out,Candidates)==Match::InvalidInput);
 TestTrue(TEXT("Unsupported category"),Catalog->ResolveReference(NS,Links[3].Reference,Out,Candidates)==Match::UnsupportedCategory);
 TestTrue(TEXT("Reference in end condition"),UDnd5eTrapHazardLibrary::CollectTrapHazardReferences(Alt,Links,Issues)&&Links.Num()==1&&
  Links[0].ContentPath.StartsWith(TEXT("/Durations/0/Description/")));
 const auto Extra=UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Doc(TEXT(R"json({"hazard":[{"name":"Sample","source":"SYN","entries":["Text."],"extra":{"x":1}}]})json"))});
 TestTrue(TEXT("Unknown fields retain evidence"),Extra.Records.Num()==1&&Extra.Records[0].PreservedFields.Num()==1&&
  Extra.Records[0].PreservedFields[0].Metadata.JsonPointer==TEXT("/hazard/0/extra")&&
  Extra.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==TEXT("Dnd5e.TrapsHazards.PreservedDeclaration");}));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTrapHazardRejectTest,"Dnd5e.TrapsHazards.Reader.AtomicFailure",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTrapHazardRejectTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eTrapHazardFixtures;
 TStrongObjectPtr<UDnd5eTrapHazardCatalogObject> Catalog(NewObject<UDnd5eTrapHazardCatalogObject>());
 const auto Good=UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements()});
 if (!TestTrue(TEXT("Fixture published"),Good.Records.Num()==4&&Good.Records[0].Ratings.Num()==2)) { return false; }
 const auto Reject=[&](const TCHAR* From,const TCHAR* To,const TCHAR* Pointer)
 {
  auto Bad=Examples();Bad.Context.RelativeFilePath=TEXT("bad.json");
  Bad.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Supplements(),Bad});
  TestTrue(Pointer,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&Result.SupplementsAttached==0&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==TEXT("bad.json")&&D.JsonPointer.StartsWith(Pointer);}));
 };
 Reject(TEXT("\"CMPX\""),TEXT("\"ENV\""),TEXT("/trap/0/trapHazType"));
 Reject(TEXT("\"tier\":2"),TEXT("\"tier\":0"),TEXT("/trap/0/rating/0/tier"));
 Reject(TEXT("\"tier\":3"),TEXT("\"tier\":2"),TEXT("/trap/0/rating/1/tier"));
 Reject(TEXT("deadly"),TEXT("unknown"),TEXT("/trap/0/rating/0/threat"));
 Reject(TEXT("\"initiative\":3"),TEXT("\"initiative\":4"),TEXT("/trap/0/initiative"));
 Reject(TEXT("\"initiative\":3,"),TEXT(""),TEXT("/trap/0/initiativeNote"));
 Reject(TEXT("\"+0\""),TEXT("\"+2x\""),TEXT("/trap/2/hauntBonus"));
 Reject(TEXT("\"special\""),TEXT("\"instant\""),TEXT("/trap/1/duration/0/condition"));
 Reject(TEXT("\"Paper Coil|ALT\""),TEXT("\"Paper Coil\""),TEXT("/trap/0/reprintedAs/0"));
 Reject(TEXT("\"otherSources\""),TEXT("\"effect\""),TEXT("/hazard/0/effect"));
 Reject(TEXT("[\"Dry paper.\"]"),TEXT("[]"),TEXT("/hazard/0/entries"));
 Reject(TEXT("\"page\":4"),TEXT("\"_copy\":{}"),TEXT("/trap/0/_copy"));
 Reject(TEXT("\"hazard\":["),TEXT("\"hazards\":["),TEXT("/hazards"));
 TestTrue(TEXT("Duplicate primary rejected"),UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Examples(),Examples()}).Status==EDnd5eJsonReadStatus::Failure);
 TestTrue(TEXT("Duplicate supplement rejected"),UDnd5eJsonTrapHazardLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements(),Supplements()}).Status==EDnd5eJsonReadStatus::Failure);
 auto Broken=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Broken[3].Kind=EDnd5eTrapHazardKind::Trap;
 TestFalse(TEXT("Category contradicts kind"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[0].Ratings[0].Tier=5;
 TestFalse(TEXT("Invalid tier"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[0].ReprintSelectors={Good.Records[3].Identity};
 TestFalse(TEXT("Cross-category reprint"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[3].Trigger=Good.Records[0].Trigger;
 TestFalse(TEXT("Trap mechanics on hazard"),Catalog->ReplaceRecords(Broken,Issues));
 FDnd5eTrapHazardRecord Copy;
 TestTrue(TEXT("Valid publication stays active"),Catalog->GetRecordCount()==4&&Catalog->TryGetRecord(Good.Records[0].Header.RecordId,Copy)&&
  Copy.Ratings.Num()==2&&Copy.Ratings[0].Tier==2&&Copy.bHasSupplementaryContent);
 return !HasAnyErrors();
}
#endif
