// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eCultBoonFixtures.h"
#include "CultsBoons/Dnd5eCultBoonLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCultBoonReaderTest,"Dnd5e.CultsBoons.Reader.PublicationsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCultBoonReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eCultBoonFixtures;
 using Kind=EDnd5eCultBoonKind;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("cult-boon-test");
 TStrongObjectPtr<UDnd5eCultBoonCatalogObject> Catalog(NewObject<UDnd5eCultBoonCatalogObject>());
 const auto Result=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Both primary arrays across files"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==3&&Catalog->GetRecordCount()==3)) { return false; }
 const auto& Cult=Result.Records[0];const auto& Boon=Result.Records[1];const auto& Next=Result.Records[2];
 TestTrue(TEXT("Identical name and source, distinct categories"),Cult.Header.RecordId!=Boon.Header.RecordId&&
  Cult.Header.RecordId.SourceKey==TEXT("dnd5e:cult:v1:sun circle|syn")&&Boon.Header.RecordId.SourceKey==TEXT("dnd5e:boon:v1:sun circle|syn"));
 TestTrue(TEXT("Kind and scope queries"),Catalog->QueryIds(NS,Kind::Cult).Num()==2&&Catalog->QueryIds(NS,Kind::Boon).Num()==1&&
  Catalog->QueryIds(TEXT("other"),Kind::Unspecified).IsEmpty());
 TestTrue(TEXT("Classification, formatted fields and provenance"),Cult.Classification==TEXT("Solar")&&
  Dnd5eBrowserText::FormatInlines(Cult.Goal)==TEXT("Find the lost lens.")&&Dnd5eBrowserText::FormatInlines(Cult.TypicalCultists)==TEXT("Keepers")&&
  Cult.Header.Provenance[0].Memberships.Num()==1&&Cult.OtherSources.Num()==1&&Cult.OtherSources[0].Page.Number==17);
 TestTrue(TEXT("Spell order and adjustment kept"),Dnd5eBrowserText::FormatInlines(Cult.SignatureSpells)==TEXT("Glimmer (cantrip), Glow (1st level)")&&
  Dnd5eBrowserText::FormatInlines(Boon.AbilityAdjustment).Contains(TEXT("equal penalty"))&&Boon.Goal.IsEmpty()&&Next.SignatureSpells.IsEmpty());
 TestTrue(TEXT("Unknown field retained"),Boon.PreservedFields.Num()==1&&Boon.PreservedFields[0].Metadata.JsonPointer==TEXT("/boon/0/future")&&
  Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==TEXT("Dnd5e.CultsBoons.PreservedDeclaration");}));
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("References at all locations"),UDnd5eCultBoonLibrary::CollectCultBoonReferences(Cult,Links,Issues)&&Links.Num()==5&&Issues.IsEmpty())) { return false; }
 TestTrue(TEXT("Cultist and spell paths"),Links[0].ContentPath.StartsWith(TEXT("/TypicalCultists/"))&&Links[1].ContentPath.StartsWith(TEXT("/SignatureSpells/"))&&
  !Links[1].Reference.bHasTargetRecordId&&Links[2].Reference.bHasTargetRecordId&&Links[3].ContentPath.StartsWith(TEXT("/Description/")));
 TArray<FDnd5eRecordId> Candidates;FDnd5eCultBoonRecord Out;
 TestTrue(TEXT("Inline boon resolves"),Catalog->ResolveReference(NS,Links[3].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Boon.Header.RecordId);
 TestTrue(TEXT("String reprint"),Catalog->ResolveReference(NS,Links[4].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Next.Header.RecordId);
 auto Bad=Links[3].Reference;Bad.TargetSelector=Cult.Identity;
 TestTrue(TEXT("Wrong category rejected"),Catalog->ResolveReference(NS,Bad,Out,Candidates)==Match::InvalidInput&&Out.Header.DisplayName.IsEmpty()&&Candidates.IsEmpty());
 TestTrue(TEXT("Another domain"),Catalog->ResolveReference(NS,Links[1].Reference,Out,Candidates)==Match::UnsupportedCategory);
 auto Omitted=Boon.Identity;Omitted.bHasSource=false;Omitted.SourceId.Reset();
 TestTrue(TEXT("Only boon candidates without source"),Catalog->MatchSelector(NS,Omitted,Candidates)==Match::MissingSource&&Candidates.Num()==1&&Candidates[0]==Boon.Header.RecordId);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCultBoonReprintTest,"Dnd5e.CultsBoons.Reader.ReprintCategories",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCultBoonReprintTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eCultBoonFixtures;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("cult-boon-test");
 TStrongObjectPtr<UDnd5eCultBoonCatalogObject> Catalog(NewObject<UDnd5eCultBoonCatalogObject>());
 const auto Result=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Tagged reprint"),Result.Records.Num()==3&&Result.Records[1].Reprints.Num()==1)) { return false; }
 const auto& Boon=Result.Records[1];const auto& Next=Result.Records[2];const auto& Link=Boon.Reprints[0];
 TestTrue(TEXT("Raw tag and UID survive category resolution"),Link.SourceTag==TEXT("boon")&&Link.SourceUid==TEXT("New Circle|NEXT")&&
  Link.Target.Category==Dnd5e::Category::Cult&&Result.Diagnostics.ContainsByPredicate([](const auto& D)
  { return D.Code==TEXT("Dnd5e.CultsBoons.ReprintCategory")&&D.RelativeFilePath==TEXT("cultsboons.json")&&D.JsonPointer==TEXT("/boon/0/reprintedAs/0/tag"); }));
 TestTrue(TEXT("Both prior printings"),Catalog->FindPriorPrintings(Next.Header.RecordId).Num()==2);
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;FDnd5eCultBoonRecord Out;TArray<FDnd5eRecordId> Candidates;
 TestTrue(TEXT("Effective reference resolves"),UDnd5eCultBoonLibrary::CollectCultBoonReferences(Boon,Links,Issues)&&Links.Num()==2&&
  Links.Last().ContentPath==TEXT("/Reprints/0/Target")&&Catalog->ResolveReference(NS,Links.Last().Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Next.Header.RecordId);
 auto Ordinary=Link.Target;Ordinary.Category=Dnd5e::Category::Boon;
 TestTrue(TEXT("No cross-category fallback for ordinary selectors"),Catalog->MatchSelector(NS,Ordinary,Candidates)==Match::NoMatch&&Candidates.IsEmpty());
 auto Elsewhere=Later();Elsewhere.Context.DatasetNamespace=TEXT("elsewhere");
 const auto Partial=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{First(),Elsewhere});
 TestTrue(TEXT("Missing target stays a boon in its own namespace"),Partial.Records.Num()==3&&Partial.Records[1].Reprints.Num()==1&&
  Partial.Records[1].Reprints[0].Target.Category==Dnd5e::Category::Boon&&Catalog->FindPriorPrintings(Partial.Records[2].Header.RecordId).IsEmpty());
 const auto Both=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{Later(),First(),Exact()});
 TestTrue(TEXT("An exact boon wins regardless of row order"),Both.Records.Num()==4&&Both.Records[2].Reprints.Num()==1&&
  Both.Records[2].Reprints[0].Target.Category==Dnd5e::Category::Boon&&Catalog->FindPriorPrintings(Both.Records[0].Header.RecordId).Num()==1&&
  Catalog->FindPriorPrintings(Both.Records[3].Header.RecordId).Contains(Boon.Header.RecordId));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCultBoonFailureTest,"Dnd5e.CultsBoons.Reader.AtomicFailures",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCultBoonFailureTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eCultBoonFixtures;
 TStrongObjectPtr<UDnd5eCultBoonCatalogObject> Catalog(NewObject<UDnd5eCultBoonCatalogObject>());
 const auto Good=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{First(),Later()});
 if (!TestTrue(TEXT("Fixture loads"),Good.Records.Num()==3&&Good.Records[0].Reprints.Num()==1)) { return false; }
 const auto Reject=[&](const TCHAR* Before,const TCHAR* After,const TCHAR* Path)
 {
  auto Bad=First();Bad.JsonText.ReplaceInline(Before,After,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{Bad,Later()});
  TestTrue(Path,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==Bad.Context.RelativeFilePath&&D.JsonPointer.StartsWith(Path);}));
 };
 Reject(TEXT("\"type\":\"Solar\""),TEXT("\"type\":7"),TEXT("/cult/0/type"));
 Reject(TEXT("\"goal\":{"),TEXT("\"goal\":{\"other\":1,"),TEXT("/cult/0/goal"));
 Reject(TEXT("\"{@creature Bell keeper||Keepers}\""),TEXT("3"),TEXT("/cult/0/cultists/entry"));
 Reject(TEXT("\"goal\":"),TEXT("\"abilityEntry\":"),TEXT("/cult/0/abilityEntry"));
 Reject(TEXT("\"abilityEntry\":"),TEXT("\"goal\":"),TEXT("/boon/0/goal"));
 Reject(TEXT("\"signatureSpells\":{\"entry\""),TEXT("\"signatureSpells\":{\"bad\""),TEXT("/cult/0/signatureSpells"));
 Reject(TEXT("\"New Circle|NEXT\""),TEXT("\"New Circle\""),TEXT("/cult/0/reprintedAs/0"));
 Reject(TEXT("\"tag\":\"boon\""),TEXT("\"tag\":\"reward\""),TEXT("/boon/0/reprintedAs/0"));
 Reject(TEXT("\"future\":"),TEXT("\"_copy\":"),TEXT("/boon/0/_copy"));
 Reject(TEXT("\"entries\":[\"The {@b light} returns.\"]"),TEXT("\"entries\":[]"),TEXT("/boon/0/entries"));
 auto Records=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Records[1].Kind=EDnd5eCultBoonKind::Cult;
 TestFalse(TEXT("Mixed category"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].AbilityAdjustment=Records[1].AbilityAdjustment;
 TestFalse(TEXT("Boon field on a cult"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].Reprints[0].Target=Records[0].Identity;
 TestFalse(TEXT("Self reprint"),Catalog->ReplaceRecords(Records,Issues));
 const auto Duplicate=UDnd5eJsonCultBoonLibrary::BuildCatalog(Catalog.Get(),{First(),First()});
 TestTrue(TEXT("Duplicate records fail without destroying old indexes"),Duplicate.Status==EDnd5eJsonReadStatus::Failure&&Duplicate.Records.IsEmpty()&&
  Catalog->GetRecordCount()==3&&Catalog->FindPriorPrintings(Good.Records[2].Header.RecordId).Num()==2);
 return !HasAnyErrors();
}
#endif
