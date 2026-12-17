// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eObjectFixtures.h"
#include "Objects/Dnd5eObjectLibrary.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eObjectReaderTest,"Dnd5e.Objects.Reader.StatisticsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eObjectReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eObjectFixtures;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("object-test");
 TStrongObjectPtr<UDnd5eObjectCatalogObject> Catalog(NewObject<UDnd5eObjectCatalogObject>());
 const auto Result=UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Supplements(),Examples()});
 if (!TestTrue(TEXT("Three primary records"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==3)) { return false; }
 const auto& R=Result.Records[0];const auto& Alt=Result.Records[1];const auto& Bare=Result.Records[2];
 TestTrue(TEXT("Copy attaches by full identity and preserves source locations"),Result.SupplementsAttached==1&&Result.UnmatchedSupplements==2&&
  R.Header.Provenance.Num()==3&&R.Header.Provenance[2].JsonPointer==TEXT("/objectFluff/1")&&R.SupplementaryContent.Entries.Num()==1&&!Alt.bHasSupplementaryContent);
 TestTrue(TEXT("Type and namespace filters"),Catalog->QueryIds(NS,EDnd5eObjectKind::SiegeWeapon).Num()==1&&Catalog->QueryIds(TEXT("other"),EDnd5eObjectKind::Unspecified).IsEmpty());
 TestTrue(TEXT("Special statistics and variable sizes"),R.Sizes.Num()==2&&R.ArmorClass.bHasValue&&R.ArmorClass.Value==14&&!R.HitPoints.bHasValue&&
  !R.HitPoints.Special.IsEmpty()&&Alt.bVariableSize&&Alt.Sizes.IsEmpty()&&!Alt.ArmorClass.bHasValue&&Alt.HitPoints.Value==20);
 TestTrue(TEXT("Partial scores and explicit zero retained"),R.bIsNpc&&R.Abilities.Num()==1&&R.Abilities[0].Ability==Dnd5e::Ability::Dexterity&&
  R.Abilities[0].Score==13&&R.Speeds.Num()==1&&R.Speeds[0].Distance.Amount.Integer==0&&Alt.Speeds.Num()==2&&Bare.Speeds.IsEmpty());
 TestTrue(TEXT("Defenses use the shared damage and condition tags"),R.DamageImmunities.Entries.Num()==1&&
  R.DamageImmunities.Entries[0].TypeTag==Dnd5e::Damage::Type::Poison&&R.ConditionImmunities.Entries.Num()==1&&
  R.ConditionImmunities.Entries[0].TypeTag==Dnd5e::Condition::Type::Blinded);
 TestTrue(TEXT("Attack and hit stay separate, ordinary action stays readable"),R.Actions.Num()==2&&R.Actions[0].AttackMode==Dnd5e::Attack::Mode::Ranged&&
  R.Actions[0].AttackEntries.Num()==1&&R.Actions[0].HitEntries.Num()==1&&!R.Actions[1].AttackMode.IsValid()&&R.Actions[1].Description.Num()==1);
 TestTrue(TEXT("Default, linked and alternate token paths"),Bare.Token.RelativePath==TEXT("objects/tokens/SYN/Stone Loop.webp")&&
  R.Token.RelativePath==TEXT("objects/tokens/SYN/Shared.webp")&&R.bCustomToken&&R.AlternateTokens.Num()==1&&R.AlternateTokens[0].RelativePath==TEXT("objects/tokens/SYN/Alternate.webp"));
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Two inline objects, HP, action, reprint"),UDnd5eObjectLibrary::CollectObjectReferences(R,Links,Issues)&&Links.Num()==5&&Issues.IsEmpty())) { return false; }
 TestTrue(TEXT("Source paths distinguish declarations"),Links[2].ContentPath.StartsWith(TEXT("/HitPoints/Special/"))&&
  Links[3].ContentPath.StartsWith(TEXT("/Actions/1/Description/"))&&Links[4].ContentPath==TEXT("/ReprintSelectors/0"));
 TArray<FDnd5eRecordId> Candidates;FDnd5eObjectRecord Out;
 const auto& Exact=Links[0].Reference;
 TestTrue(TEXT("Explicit publication and reprint agree"),Exact.bHasTargetRecordId&&Exact.TargetRecordId==Links[4].Reference.TargetRecordId&&
  Catalog->ResolveReference(NS,Exact,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Alt.Header.RecordId&&Candidates.Num()==1);
 TestTrue(TEXT("Missing publication only offers candidates"),Catalog->ResolveReference(NS,Links[1].Reference,Out,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Foreign scope"),Catalog->ResolveReference(TEXT("other"),Exact,Out,Candidates)==Match::InvalidInput&&Candidates.IsEmpty());
 auto Conflict=Exact;Conflict.TargetSelector.SourceId=TEXT("SYN");
 TestTrue(TEXT("Contradictory link"),Catalog->ResolveReference(NS,Conflict,Out,Candidates)==Match::InvalidInput);
 TestTrue(TEXT("Different categories stay separate"),Catalog->ResolveReference(NS,Links[2].Reference,Out,Candidates)==Match::UnsupportedCategory);
 TestTrue(TEXT("Special defense reference"),UDnd5eObjectLibrary::CollectObjectReferences(Alt,Links,Issues)&&Links.Num()==1&&
  Links[0].ContentPath.StartsWith(TEXT("/DamageImmunities/Entries/0/Special/")));
 auto Invalid=R;Invalid.ReprintSelectors.Reset();Invalid.ReprintSelectors.AddDefaulted();
 TestTrue(TEXT("Invalid reprint clears partial output"),!UDnd5eObjectLibrary::CollectObjectReferences(Invalid,Links,Issues)&&Links.IsEmpty()&&!Issues.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eObjectRejectTest,"Dnd5e.Objects.Reader.AtomicRejection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eObjectRejectTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eObjectFixtures;
 TStrongObjectPtr<UDnd5eObjectCatalogObject> Catalog(NewObject<UDnd5eObjectCatalogObject>());
 const auto Good=UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements()});
 if (!TestTrue(TEXT("Initial load"),Good.Records.Num()==3&&Good.Records[0].Actions.Num()==2)) { return false; }
 const auto CheckFailure=[&](const TCHAR* From,const TCHAR* To,const TCHAR* Pointer)
 {
  auto Bad=Examples();Bad.Context.RelativeFilePath=TEXT("bad.json");
  Bad.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Supplements(),Bad});
  TestTrue(Pointer,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&Result.SupplementsAttached==0&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==TEXT("bad.json")&&D.JsonPointer.StartsWith(Pointer);}));
 };
 CheckFailure(TEXT("\"SW\""),TEXT("\"unknown\""),TEXT("/object/0/objectType"));
 CheckFailure(TEXT("\"ac\":14"),TEXT("\"ac\":-1"),TEXT("/object/0/ac"));
 CheckFailure(TEXT("\"hp\":20"),TEXT("\"hp\":{}"),TEXT("/object/1/hp"));
 CheckFailure(TEXT("\"T\",\"S\""),TEXT("\"T\",\"V\""),TEXT("/object/0/size/1"));
 CheckFailure(TEXT("\"dex\":13"),TEXT("\"dex\":31"),TEXT("/object/0/dex"));
 CheckFailure(TEXT("\"RW\""),TEXT("\"bad\""),TEXT("/object/0/actionEntries/0/entries/0/attackType"));
 CheckFailure(TEXT("\"hitEntries\""),TEXT("\"missing\""),TEXT("/object/0/actionEntries/0/entries/0"));
 CheckFailure(TEXT("\"Shared\""),TEXT("\"../other\""),TEXT("/object/0/token"));
 CheckFailure(TEXT("\"Paper Engine|ALT\""),TEXT("\"Paper Engine\""),TEXT("/object/0/reprintedAs/0"));
 CheckFailure(TEXT("\"page\":4"),TEXT("\"_copy\":{}"),TEXT("/object/0/_copy"));
 const auto RejectCopy=[&](const TCHAR* Name)
 {
  auto Bad=Supplements();Bad.JsonText.ReplaceInline(TEXT("\"_copy\":{\"name\":\"Parent\""),*FString::Printf(TEXT("\"_copy\":{\"name\":\"%s\""),Name));
  const auto Result=UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Examples(),Bad});
  TestTrue(TEXT("Invalid copy fails with its source location"),Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&
   Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.RelativeFilePath==TEXT("fluff-objects.json")&&D.JsonPointer==TEXT("/objectFluff/0/_copy");}));
 };
 RejectCopy(TEXT("Missing"));RejectCopy(TEXT("Paper Engine"));
 TestTrue(TEXT("Duplicate primary rejected"),UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Examples(),Examples()}).Status==EDnd5eJsonReadStatus::Failure);
 TestTrue(TEXT("Duplicate supplement rejected"),UDnd5eJsonObjectLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements(),Supplements()}).Status==EDnd5eJsonReadStatus::Failure);
 auto Broken=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Broken[0].Actions[0].HitEntries.Reset();
 TestFalse(TEXT("Attack without a hit"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[0].HitPoints.bHasValue=true;
 TestFalse(TEXT("Simultaneous fixed and special HP"),Catalog->ReplaceRecords(Broken,Issues));
 Broken=Good.Records;Broken[0].Token.RelativePath=TEXT("../unsafe.webp");
 TestFalse(TEXT("Unsafe media path"),Catalog->ReplaceRecords(Broken,Issues));
 FDnd5eObjectRecord Copy;
 TestTrue(TEXT("Failed replacements retain prior valid data"),Catalog->GetRecordCount()==3&&Catalog->TryGetRecord(Good.Records[0].Header.RecordId,Copy)&&
  Copy.Actions.Num()==2&&Copy.bHasSupplementaryContent);
 auto Later=Examples();Later.JsonText.ReplaceInline(TEXT("\"page\":4"),TEXT("\"future\":42"));
 const auto Future=FDnd5eJsonObjectReader::ReadDocuments({Later});
 TestTrue(TEXT("Unknown primary fields remain inspectable"),Future.Records.Num()==3&&Future.Records[0].PreservedFields.Num()==1&&
  Future.Records[0].PreservedFields[0].Field==TEXT("future")&&Future.Records[0].PreservedFields[0].SourceJson==TEXT("42"));
 return !HasAnyErrors();
}
#endif
