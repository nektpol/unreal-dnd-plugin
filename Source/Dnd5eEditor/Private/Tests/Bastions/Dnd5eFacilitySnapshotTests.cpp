// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/GarbageCollection.h"
#include "Subsystems/Bastions/Dnd5eEditorFacilityDatasetSubsystem.h"
#include "Bastions/Dnd5eFacilityLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Rewards/Dnd5eRewardLibrary.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eFacilitySnapshotTest,"Dnd5e.Bastions.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eFacilitySnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eBastionsRoot="),Root)) { AddInfo(TEXT("No local Bastions data directory supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eBastionsArtworkRoot="),ArtRoot);
 const FString NS=TEXT("bastion-audit");
 using Kind=EDnd5eFacilityKind;
 using Match=EDnd5eOptionMatchStatus;
 using Requirement=EDnd5eOptionRequirementKind;
 TStrongObjectPtr<UDnd5eEditorFacilityDatasetSubsystem> Session(NewObject<UDnd5eEditorFacilityDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true,Root);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Bastions.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();auto* Rewards=Session->GetRewardCatalog();
 if (!TestTrue(TEXT("Facilities and rewards publish together"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Rewards&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 const auto Basic=Catalog->QueryIds(NS,Kind::Basic).Num(),Special=Catalog->QueryIds(NS,Kind::Special).Num();
 TestTrue(TEXT("All source rows"),Ids.Num()==70&&Basic==6&&Special==64&&Rewards->GetRecordCount()==278);
 int32 Spaces=0,Staff=0,Minimum=0,Specific=0,Alternatives=0,Terms=0,AnyFocus=0,Extras=0,Lore=0,Images=0,Decoded=0;
 int32 Preserved=0,Refs=0,SameDomain=0,Forward=0,Reverse=0;
 TMap<int32,int32> Levels;
 TMap<EDnd5eFacilityOrder,int32> Orders;
 TMap<Requirement,int32> Kinds;
 TSet<FString> Pairs,Backlinks,LinkedFacilities,LinkedRewards;
 for (const auto& Id:Ids)
 {
  FDnd5eFacility F;
  if (!TestTrue(TEXT("Facility identity round trip"),Catalog->TryGetRecord(Id,F)&&F.Header.RecordId==Id)) { continue; }
  const auto Preview=Dnd5eBrowserText::FormatDescription(F.Description).ToString();
  TestTrue(TEXT("Readable text and publication evidence"),!F.SourceRecordJson.IsEmpty()&&!Preview.IsEmpty()&&!Preview.Contains(TEXT("{@"))&&
   !Preview.Contains(TEXT("[See typed details]"))&&!Preview.Contains(TEXT("[Annotation]"))&&F.Header.Provenance.Num()==1+int32(F.bHasSupplementaryContent));
  Preserved+=F.PreservedFields.Num();Spaces+=F.Spaces.Num();Staff+=F.Hirelings.Num();
  if (F.Kind==Kind::Special) { ++Levels.FindOrAdd(F.Level); }
  for (const auto Order:F.Orders) { ++Orders.FindOrAdd(Order); }
  for (const auto& H:F.Hirelings)
  {
   Minimum+=H.Kind==EDnd5eHirelingCountKind::Minimum;
   Specific+=H.Space!=EDnd5eFacilitySpace::Unspecified;
  }
  Alternatives+=F.Prerequisites.Num();
  for (const auto& A:F.Prerequisites)
  {
   Terms+=A.AllOf.Num();
   for (const auto& Q:A.AllOf)
   {
    ++Kinds.FindOrAdd(Q.Kind);
    AnyFocus+=Q.Kind==Requirement::SpellcastingFocus&&Q.bFlag;
   }
  }
  const auto& Extra=F.SupplementaryContent;
  Extras+=F.bHasSupplementaryContent;Lore+=!Extra.Entries.IsEmpty();
  TestTrue(TEXT("Hints and attached content agree for this snapshot"),
   (F.SupplementaryTextHint==EDnd5eDataAvailability::Present)==!Extra.Entries.IsEmpty()&&
   (F.SupplementaryImagesHint==EDnd5eDataAvailability::Present)==!Extra.Images.IsEmpty());
  for (const auto& Block:Extra.Images)
  {
   FDnd5eImageContent Image;
   if (!TestTrue(TEXT("Local artwork descriptor"),UDnd5eContentLibrary::TryGetImage(Block,Image)&&Image.Resource.Kind==EDnd5eMediaReferenceKind::DatasetRelative)) { continue; }
   ++Images;
   if (bArtwork)
   {
    const auto Art=Dnd5eBrowserArtwork::LoadLocal(Image.Resource,ArtRoot,320);
    if (TestTrue(TEXT("Real artwork decodes"),Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
   }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Complete typed traversal"),UDnd5eFacilityLibrary::CollectFacilityReferences(F,Links,Issues)&&Issues.IsEmpty());
  Refs+=Links.Num();
  for (const auto& Link:Links)
  {
   const auto& Ref=Link.Reference;
   TArray<FDnd5eRecordId> Candidates;
   if (Ref.TargetSelector.Category==Dnd5e::Category::Reward)
   {
    FDnd5eReward Target;
    if (TestTrue(TEXT("Reward reference resolves exactly"),Ref.bHasTargetRecordId&&Rewards->ResolveReference(NS,Ref,Target,Candidates)==Match::Matched))
    {
     ++Forward;Pairs.Add(Id.SourceKey+TEXT(" -> ")+Target.Header.RecordId.SourceKey);
     LinkedFacilities.Add(Id.SourceKey);LinkedRewards.Add(Target.Header.RecordId.SourceKey);
    }
   }
   if (Ref.TargetSelector.Category==Dnd5e::Category::Facility)
   {
    FDnd5eFacility Target;
    if (TestTrue(TEXT("Facility cross-link resolves"),Ref.bHasTargetRecordId&&Catalog->ResolveReference(NS,Ref,Target,Candidates)==Match::Matched)) { ++SameDomain; }
   }
  }
 }
 TStrongObjectPtr<UDnd5eEditorRewardDatasetSubsystem> ReverseSession(NewObject<UDnd5eEditorRewardDatasetSubsystem>());
 const auto& Back=ReverseSession->LoadSelection(Root,NS,true,TEXT(""),Root);
 if (!TestTrue(TEXT("Reward session loads facility previews"),Back.Status==EDnd5eJsonReadStatus::Success&&ReverseSession->GetCatalog()&&ReverseSession->GetFacilityCatalog())) { return false; }
 for (const auto& Id:ReverseSession->GetCatalog()->QueryIds(NS,TEXT("")))
 {
  FDnd5eReward Reward;
  if (!ReverseSession->GetCatalog()->TryGetRecord(Id,Reward)||Reward.Facilities.IsEmpty()) { continue; }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Collect reward links"),UDnd5eRewardLibrary::CollectRewardReferences(Reward,Links,Issues));
  for (const auto& Link:Links)
  {
   if (!Link.ContentPath.StartsWith(TEXT("/Facilities/"))) { continue; }
   FDnd5eFacility F;TArray<FDnd5eRecordId> Matches;
   if (TestTrue(TEXT("Reverse facility link resolves exactly"),Link.Reference.bHasTargetRecordId&&
       ReverseSession->GetFacilityCatalog()->ResolveReference(NS,Link.Reference,F,Matches)==Match::Matched))
   { ++Reverse;Backlinks.Add(F.Header.RecordId.SourceKey+TEXT(" -> ")+Id.SourceKey); }
  }
 }
 TestTrue(TEXT("Source level distribution"),Levels.Num()==4&&Levels.FindRef(5)==21&&Levels.FindRef(9)==22&&Levels.FindRef(13)==14&&Levels.FindRef(17)==7);
 using Order=EDnd5eFacilityOrder;
 TestTrue(TEXT("All six order types"),Orders.Num()==6&&Orders.FindRef(Order::Craft)==10&&Orders.FindRef(Order::Harvest)==5&&Orders.FindRef(Order::Research)==13&&
  Orders.FindRef(Order::Empower)==18&&Orders.FindRef(Order::Recruit)==11&&Orders.FindRef(Order::Trade)==7);
 TestTrue(TEXT("Space alternatives and staffing"),Spaces==92&&Staff==68&&Specific==8&&Minimum==1);
 TestTrue(TEXT("Combined prerequisites and individual forms"),Alternatives==34&&Terms==36&&Kinds.FindRef(Requirement::Membership)==17&&
  Kinds.FindRef(Requirement::SpellcastingFocus)==12&&AnyFocus==3&&Kinds.FindRef(Requirement::OtherSummary)==5&&
  Kinds.FindRef(Requirement::Proficiency)==1&&Kinds.FindRef(Requirement::Expertise)==1);
 TestTrue(TEXT("All supplements join and decode if selected"),Extras==16&&Lore==1&&Images==15&&(!bArtwork||Decoded==15));
 TestTrue(TEXT("Same facility and reward pairs in both directions"),Forward==30&&Reverse==30&&Pairs.Num()==30&&
  Backlinks.Num()==30&&Pairs.Difference(Backlinks).IsEmpty()&&LinkedFacilities.Num()==12&&LinkedRewards.Num()==29);
 TestEqual(TEXT("One intra-catalog link"),SameDomain,1);
 TestEqual(TEXT("All named reference occurrences including skill prerequisite"),Refs,240);
 TestEqual(TEXT("All declarations mapped"),Preserved,0);
 const FString Report=FString::Printf(TEXT("Metric\tCount\nFacilities\t%d\nBasic\t%d\nSpecial\t%d\nSpaces\t%d\nStaffing\t%d\nSpaceSpecific\t%d\nMinimum\t%d\nPrerequisites\t%d\nTerms\t%d\nSupplements\t%d\nLore\t%d\nImages\t%d\nDecoded\t%d\nReferences\t%d\nFacilityLinks\t%d\nRewardLinks\t%d\nBacklinks\t%d\nDistinctRewards\t%d\nDistinctFacilities\t%d\nPreservedFields\t%d\n"),
  Ids.Num(),Basic,Special,Spaces,Staff,Specific,Minimum,Alternatives,Terms,Extras,Lore,Images,Decoded,Refs,SameDomain,Forward,Reverse,LinkedRewards.Num(),LinkedFacilities.Num(),Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/BastionAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Missing=FPaths::Combine(Root,TEXT("missing-directory"));
 const auto Failed=Session->LoadSelection(Root,NS,true,Missing).Status;
 TestTrue(TEXT("Failed reward load retains both catalogs"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Session->GetRewardCatalog()==Rewards&&Changes==1);
 auto* Old=ReverseSession->GetCatalog();auto* Definitions=ReverseSession->GetFacilityCatalog();
 const auto ReverseFailed=ReverseSession->LoadSelection(Root,NS,true,TEXT(""),Missing).Status;
 TestTrue(TEXT("Failed facility load retains both catalogs"),ReverseFailed==EDnd5eJsonReadStatus::Failure&&ReverseSession->GetCatalog()==Old&&ReverseSession->GetFacilityCatalog()==Definitions);
 const auto Plain=Session->LoadSelection(Root,NS,false).Status;
 TestTrue(TEXT("Standalone facilities load"),Plain==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==70&&!Session->GetRewardCatalog()&&Changes==2);
 return !HasAnyErrors();
}
#endif
