// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/GarbageCollection.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Rewards/Dnd5eRewardLibrary.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

namespace Dnd5eRewardFixtures
{
 FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("rewards.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("reward-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }
 FDnd5eJsonDocument Primary()
 {
  return Doc(TEXT(R"json({"reward":[
   {"name":"Invented Memory","type":"Charm","rarity":"rare","source":"SYN","page":10,
    "entries":["Find {@reward Invented Memory|NEXT} or {@reward Invented Memory}. See {@creature Mistling|SYN|variant|Mistling detail}.",
     {"type":"statblockInline","statblockType":"object","statblockData":{"name":"Glass Finch","isNpc":true,"source":"SYN","page":11,
      "size":["T"],"objectType":"U","creatureType":"construct","hp":2,"speed":{"walk":15},"immune":["cold"],"conditionImmune":["poisoned"]}}],
    "additionalSpells":[{"innate":{"_":{"limited":{"1e":["invented song|SYN#3","invented note"]}}},"ability":{"choose":["int","wis"]}}],
    "seeAlsoFacility":["invented hall|SYN"],"otherSources":[{"source":"OTHER","page":5}],
    "reprintedAs":["Invented Memory|NEXT",{"tag":"feat","uid":"Invented Gift|NEXT"}]},
   {"name":"Invented Memory","source":"NEXT","type":"Boon","entries":["Second publication."]}
  ]})json"));
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRewardReaderTest,"Dnd5e.Rewards.Reader.RecordsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRewardReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eRewardFixtures;
 const auto Fluff=Doc(TEXT(R"json({"rewardFluff":[{"name":"Invented Memory","source":"SYN","entries":["History."]},{"name":"Unmatched","source":"SYN","entries":[]}]})json"),TEXT("extra.json"));
 TStrongObjectPtr<UDnd5eRewardCatalogObject> Catalog(NewObject<UDnd5eRewardCatalogObject>());
 auto Read=UDnd5eJsonRewardLibrary::BuildCatalog(Catalog.Get(),{Fluff,Primary()});
 if (!TestTrue(TEXT("Both publications load independently"),Read.Status==EDnd5eJsonReadStatus::Success&&Read.Records.Num()==2)) { return false; }
 const auto& R=Read.Records[0];
 TestTrue(TEXT("Supplement matches by publication in either order"),Read.SupplementsAttached==1&&Read.UnmatchedSupplements==1&&R.bHasSupplementaryContent&&!Read.Records[1].bHasSupplementaryContent&&R.Header.Provenance.Num()==2);
 TestTrue(TEXT("Rarity, publication, facility, feat and reward targets"),R.Rarity==TEXT("rare")&&R.OtherSources.Num()==1&&R.Facilities.Num()==1&&R.Facilities[0].Category==Dnd5e::Category::Facility&&R.ReprintSelectors.Num()==2&&R.ReprintSelectors[0].Category==Dnd5e::Category::Reward&&R.ReprintSelectors[1].Category==Dnd5e::Category::Feat);
 TestTrue(TEXT("Spell choices and usage"),R.AdditionalSpells.Num()==1&&R.AdditionalSpells[0].AbilityChoices.Num()==2&&R.AdditionalSpells[0].Grants.Num()==2&&R.AdditionalSpells[0].Grants[0].Usage.bEach&&R.AdditionalSpells[0].Grants[0].Spells.Num()==1&&R.AdditionalSpells[0].Grants[0].Spells[0].CastLevel==3);
 FDnd5eInlineObjectContent Object;
 TestTrue(TEXT("Inline object stays in order"),R.Description.Num()==2&&UDnd5eContentLibrary::TryGetInlineObject(R.Description[1],Object)&&
  Object.Name==TEXT("Glass Finch")&&Object.bIsNpc&&Object.HitPoints==2&&Object.WalkingSpeed.Amount.Integer==15&&Object.Sizes.Num()==1&&Object.Sizes[0]==EDnd5eSize::Tiny&&Object.DamageImmunities.Contains(TEXT("cold")));
 TestTrue(TEXT("Preview includes inline stats"),Dnd5eBrowserText::FormatDescription(R.Description).ToString().Contains(TEXT("Glass Finch")));
 TestEqual(TEXT("Type query"),Catalog->QueryIds(TEXT("reward-test"),TEXT("charm")).Num(),1);
 TestEqual(TEXT("Namespace boundary"),Catalog->QueryIds(TEXT("elsewhere"),TEXT("")).Num(),0);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Three prose, two spell, two reprint and one facility occurrence"),UDnd5eRewardLibrary::CollectRewardReferences(R,Refs,Issues)&&Refs.Num()==8)) { return false; }
 FDnd5eReward Copy;TArray<FDnd5eRecordId> Candidates;
 TestTrue(TEXT("Qualified reward reference carries exact ID"),Refs[0].Reference.bHasTargetRecordId&&Catalog->ResolveReference(TEXT("reward-test"),Refs[0].Reference,Copy,Candidates)==EDnd5eOptionMatchStatus::Matched&&Copy.Identity.SourceId==TEXT("NEXT"));
 TestTrue(TEXT("Omitted publication retains both candidates"),Catalog->ResolveReference(TEXT("reward-test"),Refs[1].Reference,Copy,Candidates)==EDnd5eOptionMatchStatus::MissingSource&&Candidates.Num()==2&&Copy.Header.DisplayName.IsEmpty());
 auto Conflict=Refs[0].Reference;Conflict.TargetSelector.SourceId=TEXT("SYN");
 TestTrue(TEXT("Conflicting selectors rejected"),Catalog->ResolveReference(TEXT("reward-test"),Conflict,Copy,Candidates)==EDnd5eOptionMatchStatus::InvalidInput&&Candidates.IsEmpty());
 TestTrue(TEXT("Creature link retains its opaque fourth component independently from its selector"),Refs[2].Reference.TargetSelector.Category==Dnd5e::Category::Creature&&
  Refs[2].Reference.TargetSelector.Name==TEXT("Mistling")&&Refs[2].Reference.TargetFragment==TEXT("Mistling detail"));
 if (R.Facilities.IsEmpty()) { return false; }
 auto Broken=R;Broken.Facilities[0].Name.Reset();
 TestTrue(TEXT("Invalid late link clears earlier occurrences"),!UDnd5eRewardLibrary::CollectRewardReferences(Broken,Refs,Issues)&&Refs.IsEmpty()&&!Issues.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRewardRejectTest,"Dnd5e.Rewards.Reader.AtomicRejection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRewardRejectTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eRewardFixtures;
 TStrongObjectPtr<UDnd5eRewardCatalogObject> Catalog(NewObject<UDnd5eRewardCatalogObject>());
 const auto Good=UDnd5eJsonRewardLibrary::BuildCatalog(Catalog.Get(),{Primary()});
 if (!TestTrue(TEXT("Initial catalog ready"),Good.Records.Num()==2&&!Good.Records[0].Facilities.IsEmpty())) { return false; }
 for (const TCHAR* Fields:{TEXT("\"type\":false"),TEXT("\"type\":\"Gift\",\"seeAlsoFacility\":[\"bad|source|extra\"]"),
   TEXT("\"type\":\"Gift\",\"reprintedAs\":[\"no source\"]"),TEXT("\"type\":\"Gift\",\"additionalSpells\":[{\"innate\":{\"_\":{\"limited\":{\"0\":[\"echo\"]}}}}]"),
   TEXT("\"type\":\"Gift\",\"_copy\":{}")})
 {
  const auto Bad=Doc(FString::Printf(TEXT("{\"reward\":[{\"name\":\"Broken\",\"source\":\"S\",\"entries\":[],%s}]}"),Fields),TEXT("bad.json"));
  const auto R=UDnd5eJsonRewardLibrary::BuildCatalog(Catalog.Get(),{Primary(),Bad});
  TestTrue(TEXT("Failure returns a located diagnostic and no partial rows"),R.Status==EDnd5eJsonReadStatus::Failure&&R.Records.IsEmpty()&&R.Diagnostics.ContainsByPredicate([](const auto& D){return D.RelativeFilePath==TEXT("bad.json")&&D.JsonPointer.StartsWith(TEXT("/reward/0"));}));
 }
 TestTrue(TEXT("Duplicate primary rejected"),UDnd5eJsonRewardLibrary::BuildCatalog(Catalog.Get(),{Primary(),Primary()}).Status==EDnd5eJsonReadStatus::Failure);
 auto Invalid=Good.Records;Invalid[0].Facilities[0].Category=Dnd5e::Category::Feat;
 TArray<FDnd5eDiagnostic> Issues;
 TestFalse(TEXT("Native validation rejects an incorrect facility category"),Catalog->ReplaceRecords(Invalid,Issues));
 FDnd5eReward Copy;
 TestTrue(TEXT("Previously published data survives every failure"),Catalog->TryGetRecord(Good.Records[0].Header.RecordId,Copy)&&Copy.Facilities.Num()==1&&Copy.Facilities[0].Category==Dnd5e::Category::Facility);
 const auto Future=FDnd5eJsonRewardReader::ReadDocuments({Doc(TEXT(R"json({"reward":[{"name":"Future","type":"New","source":"S","entries":[],"futureField":42}]})json"))});
 TestTrue(TEXT("Unrecognized fields retained with evidence"),Future.Records.Num()==1&&Future.Records[0].PreservedFields.Num()==1&&Future.Records[0].PreservedFields[0].SourceJson==TEXT("42"));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRewardSnapshotTest,"Dnd5e.Rewards.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRewardSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eRewardsRoot="),Root)) { AddInfo(TEXT("No local reward root supplied."));return true; }
 const FString NS=TEXT("reward-local");
 TStrongObjectPtr<UDnd5eEditorRewardDatasetSubsystem> Session(NewObject<UDnd5eEditorRewardDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true,Root);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||D.Code==TEXT("Dnd5e.Rewards.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();auto* Options=Session->GetOptionCatalog();
 if (!TestTrue(TEXT("Reward and feat definitions publish together"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Options&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,TEXT(""));
 TestEqual(TEXT("All source rewards"),Ids.Num(),278);
 const TMap<FString,int32> Counts={{TEXT("Charm"),138},{TEXT("Piety Trait"),60},{TEXT("Boon"),26},{TEXT("Blessing"),22},{TEXT("Fragment of Suffering"),9},
  {TEXT("Inhabitation"),9},{TEXT("Draconic Gift"),8},{TEXT("Curse"),4},{TEXT("Other"),2}};
 for (const auto& Pair:Counts) { TestEqual(*Pair.Key,Catalog->QueryIds(NS,Pair.Key).Num(),Pair.Value); }
 int32 Sets=0,Spells=0,WithSource=0,Levels=0,Facilities=0,RewardLinks=0,Feats=0,Objects=0,Rarities=0,Refs=0,Preserved=0,Extras=0;
 TSet<FString> FacilityKeys;
 for (const auto& Id:Ids)
 {
  FDnd5eReward R;
  if (!TestTrue(TEXT("Read reward by exact ID"),Catalog->TryGetRecord(Id,R))) { continue; }
  TestTrue(TEXT("Nonempty description and source evidence"),!R.Description.IsEmpty()&&!R.SourceRecordJson.IsEmpty()&&UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid);
  Preserved+=R.PreservedFields.Num();Sets+=R.AdditionalSpells.Num();Rarities+=!R.Rarity.IsEmpty();Extras+=R.bHasSupplementaryContent;
  for (const auto& Set:R.AdditionalSpells)
  {
   for (const auto& Grant:Set.Grants)
   {
    for (const auto& Spell:Grant.Spells) { ++Spells;WithSource+=Spell.Selector.bHasSource;Levels+=Spell.bHasCastLevel; }
   }
  }
  for (const auto& Target:R.ReprintSelectors)
  {
   TArray<FDnd5eRecordId> Matches;
   const bool bFeat=Target.Category==Dnd5e::Category::Feat;
   const auto Status=bFeat?Options->MatchSelector(NS,Target,Matches):Catalog->MatchSelector(NS,Target,Matches);
   if (TestTrue(TEXT("Each reprint resolves to its exact declared target"),Status==EDnd5eOptionMatchStatus::Matched&&Matches.Num()==1&&Matches[0].Category==Target.Category))
   { if (bFeat) { ++Feats; }else { ++RewardLinks; } }
  }
  for (const auto& F:R.Facilities)
  {
   TestTrue(TEXT("Qualified facility selector"),F.bHasSource&&F.Category==Dnd5e::Category::Facility);
   FacilityKeys.Add(F.Name+TEXT("|")+F.SourceId);++Facilities;
  }
  for (const auto& Block:R.Description)
  {
   FDnd5eInlineObjectContent Object;
   if (UDnd5eContentLibrary::TryGetInlineObject(Block,Object))
   {
    ++Objects;
    TestTrue(TEXT("Inline objects have typed movement and visible details"),Object.WalkingSpeed.Unit==EDnd5eDistanceUnit::Feet&&Object.WalkingSpeed.Amount.Integer==10&&
     Object.HitPoints==1&&Object.bIsNpc&&Object.Sizes.Num()==1&&Object.Sizes[0]==EDnd5eSize::Tiny&&Dnd5eBrowserText::FormatDescription({Block}).ToString().Contains(Object.Name));
   }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Full reward reference inventory"),UDnd5eRewardLibrary::CollectRewardReferences(R,Links,Issues));Refs+=Links.Num();
 }
 TestTrue(TEXT("All spell sets, named selections, publications and levels"),Sets==89&&Spells==113&&WithSource==22&&Levels==18);
 TestTrue(TEXT("All reprints and facilities"),RewardLinks==14&&Feats==11&&Facilities==30&&FacilityKeys.Num()==12);
 TestTrue(TEXT("All rarities and inline objects"),Rarities==8&&Objects==3);
 TestTrue(TEXT("No unmodeled source fields or invented lore"),Preserved==0&&Extras==0);
 const FString Report=FString::Printf(TEXT("Metric\tCount\nRewards\t%d\nTypes\t%d\nRarities\t%d\nSpellSets\t%d\nSpells\t%d\nExplicitSpellSources\t%d\nCastLevels\t%d\nFacilityLinks\t%d\nUniqueFacilities\t%d\nRewardReprints\t%d\nFeatReprints\t%d\nInlineObjects\t%d\nReferences\t%d\nPreservedFields\t%d\nSupplements\t%d\n"),
  Ids.Num(),Counts.Num(),Rarities,Sets,Spells,WithSource,Levels,Facilities,FacilityKeys.Num(),RewardLinks,Feats,Objects,Refs,Preserved,Extras);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/RewardAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(Root,NS,false,FPaths::Combine(Root,TEXT("missing-options"))).Status;
 TestTrue(TEXT("Failed option reload preserves both snapshots"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Session->GetOptionCatalog()==Options&&Changes==1);
 const auto Plain=Session->LoadSelection(Root,NS,false).Status;
 TestTrue(TEXT("Primary file works independently"),Plain==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==278&&!Session->GetOptionCatalog()&&Changes==2);
 return !HasAnyErrors();
}
#endif
