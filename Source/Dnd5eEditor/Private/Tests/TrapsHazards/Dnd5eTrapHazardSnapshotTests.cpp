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
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "TrapsHazards/Dnd5eTrapHazardLibrary.h"
#include "Readers/Objects/Dnd5eJsonObjectLibrary.h"
#include "Objects/Dnd5eObjectLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTrapHazardSnapshotTest,"Dnd5e.TrapsHazards.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTrapHazardSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eTrapsHazardsRoot="),Root)) { AddInfo(TEXT("No local traps and hazards root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eTrapsHazardsArtworkRoot="),ArtRoot);
 const FString NS=TEXT("trap-hazard-audit");
 using Kind=EDnd5eTrapHazardKind;
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorTrapHazardDatasetSubsystem> Session(NewObject<UDnd5eEditorTrapHazardDatasetSubsystem>());
 TStrongObjectPtr<UDnd5eTrapHazardCatalogObject> Check(NewObject<UDnd5eTrapHazardCatalogObject>());
 const auto Joined=UDnd5eJsonTrapHazardLibrary::LoadCatalog(Check.Get(),Root,NS,true);
 TestTrue(TEXT("All supplemental rows joined"),Joined.Status==EDnd5eJsonReadStatus::Success&&Joined.SupplementsAttached==8&&Joined.UnmatchedSupplements==0);
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.TrapsHazards.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 TestTrue(TEXT("Trap and hazard subtypes"),Ids.Num()==110&&Catalog->QueryIds(NS,Kind::ComplexTrap).Num()==4&&
  Catalog->QueryIds(NS,Kind::Hazard).Num()==33&&Catalog->QueryIds(NS,Kind::EldritchStorm).Num()==4);
 int32 Traps=0,Hazards=0,Ratings=0,Multi=0,Triggers=0,Effects=0,Countermeasures=0,Initiatives=0,Notes=0;
 int32 Active=0,Dynamic=0,Constant=0,Instant=0,Special=0,Haunts=0,Zero=0,OtherSources=0,Memberships=0;
 int32 TrapImages=0,HazardImages=0,Decoded=0,Preserved=0,Refs=0,Reprints=0,Matched=0,Omitted=0;
 TSet<FString> Sources,Files;
 const auto Preview=[&](const TArray<FDnd5eContentBlock>& Blocks,const FString& Pointer)
 {
  if (Blocks.IsEmpty()) { return; }
  const auto Value=Dnd5eBrowserText::FormatDescription(Blocks).ToString();
  TestTrue(*Pointer,!Value.IsEmpty()&&!Value.Contains(TEXT("{@"))&&!Value.Contains(TEXT("[See typed details]"))&&!Value.Contains(TEXT("[Annotation]")));
 };
 for (const auto& Id:Ids)
 {
  FDnd5eTrapHazardRecord R;
  if (!TestTrue(TEXT("ID round trip"),Catalog->TryGetRecord(Id,R)&&R.Header.RecordId==Id)) { continue; }
  const bool bTrap=Id.Category==Dnd5e::Category::Trap;
  Traps+=bTrap;Hazards+=Id.Category==Dnd5e::Category::Hazard;Sources.Add(R.Identity.SourceId);
  Ratings+=R.Ratings.Num();Multi+=R.Ratings.Num()>1;OtherSources+=R.OtherSources.Num();Memberships+=R.Header.Provenance[0].Memberships.Num();
  Triggers+=!R.Trigger.IsEmpty();Effects+=!R.Effect.IsEmpty();Countermeasures+=!R.Countermeasures.IsEmpty();
  Initiatives+=R.Initiative!=EDnd5eTrapInitiative::Unspecified;Notes+=!R.InitiativeNote.IsEmpty();
  Active+=!R.ActiveElements.IsEmpty();Dynamic+=!R.DynamicElements.IsEmpty();Constant+=!R.ConstantElements.IsEmpty();
  Haunts+=R.bHasHauntBonus;Zero+=R.bHasHauntBonus&&R.HauntBonus==0;Preserved+=R.PreservedFields.Num();
  const auto& P=R.Header.Provenance[0].JsonPointer;
  for (const auto* Blocks:{&R.Description,&R.Trigger,&R.Effect,&R.Countermeasures,&R.ActiveElements,&R.DynamicElements,&R.ConstantElements}) { Preview(*Blocks,P); }
  for (const auto& D:R.Durations)
  {
   Instant+=D.Kind==EDnd5eDurationKind::Instantaneous;Special+=D.Kind==EDnd5eDurationKind::Special;
   Preview(D.Description,P);
  }
  TestTrue(TEXT("Art hint and attachment agree"),(R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)==R.bHasSupplementaryContent);
  for (const auto& Block:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent Image;
   if (!TestTrue(TEXT("Gallery image"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { continue; }
   if (bTrap) { ++TrapImages; }else { ++HazardImages; }
   Files.Add(Image.Resource.RelativePath);
   if (!bArtwork) { continue; }
   const auto Art=Dnd5eBrowserArtwork::LoadLocal(Image.Resource,ArtRoot,320);
   if (TestTrue(*Image.Resource.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Complete typed traversal"),UDnd5eTrapHazardLibrary::CollectTrapHazardReferences(R,Links,Issues)&&Issues.IsEmpty());
  Refs+=Links.Num();
  for (const auto& Link:Links)
  {
   const auto& Ref=Link.Reference;
   if (!Dnd5e::TrapsHazards::IsCategory(Ref.TargetSelector.Category)) { continue; }
   FDnd5eTrapHazardRecord Target;TArray<FDnd5eRecordId> Candidates;
   const auto Status=Catalog->ResolveReference(NS,Ref,Target,Candidates);
   if (!Ref.TargetSelector.bHasSource) { Omitted+=Status==Match::MissingSource&&Target.Header.DisplayName.IsEmpty();continue; }
   if (!TestTrue(*P,Ref.bHasTargetRecordId&&Status==Match::Matched&&Target.Header.RecordId!=Id)) { continue; }
   if (Link.ContentPath.StartsWith(TEXT("/ReprintSelectors/"))) { ++Reprints; }else { ++Matched; }
  }
 }
 TestTrue(TEXT("Publication totals"),Traps==37&&Hazards==73&&Sources.Num()==14&&OtherSources==2&&Memberships==30);
 TestTrue(TEXT("Ratings and triggers"),Ratings==52&&Multi==6&&Triggers==22&&Effects==10&&Countermeasures==14);
 TestTrue(TEXT("Complex traps"),Initiatives==4&&Notes==1&&Active==4&&Dynamic==4&&Constant==2);
 TestTrue(TEXT("Durations and bonuses"),Instant==7&&Special==1&&Haunts==4&&Zero==1);
 TestTrue(TEXT("Artwork totals"),TrapImages==5&&HazardImages==3&&Files.Num()==8&&(!bArtwork||Decoded==8));
 TestEqual(TEXT("All published reprints resolved"),Reprints,23);
 TestTrue(TEXT("Explicit and omitted hazard links"),Matched==1&&Omitted==1);
 TestEqual(TEXT("Record references including reprints"),Refs,359);
 TestEqual(TEXT("All fields modeled"),Preserved,0);
 FString ObjectsRoot;
 if (FParse::Value(FCommandLine::Get(),TEXT("Dnd5eObjectsRoot="),ObjectsRoot))
 {
  TStrongObjectPtr<UDnd5eObjectCatalogObject> Objects(NewObject<UDnd5eObjectCatalogObject>());
  const auto ObjectData=UDnd5eJsonObjectLibrary::LoadCatalog(Objects.Get(),ObjectsRoot,NS,false);
  int32 Matches=0,Missing=0;
  for (const auto& Object:ObjectData.Records)
  {
   TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
   TestTrue(TEXT("Object references"),UDnd5eObjectLibrary::CollectObjectReferences(Object,Links,Issues));
   for (const auto& Link:Links)
   {
    if (Link.Reference.TargetSelector.Category!=Dnd5e::Category::Hazard) { continue; }
    FDnd5eTrapHazardRecord Target;TArray<FDnd5eRecordId> Candidates;
    const auto Status=Catalog->ResolveReference(NS,Link.Reference,Target,Candidates);
    Matches+=Status==Match::Matched&&Target.Identity.Category==Dnd5e::Category::Hazard;
    Missing+=Status==Match::MissingSource&&Target.Header.DisplayName.IsEmpty()&&!Candidates.IsEmpty();
   }
  }
  TestTrue(TEXT("Objects can resolve hazards in the same namespace"),Matches==1&&Missing==2);
 }
 const FString Report=FString::Printf(TEXT("Metric\tCount\nTraps\t%d\nHazards\t%d\nPublications\t%d\nCitations\t%d\nMemberships\t%d\nRatings\t%d\nMultiTier\t%d\nTriggers\t%d\nEffects\t%d\nCountermeasures\t%d\nInitiatives\t%d\nInitiativeNotes\t%d\nActive\t%d\nDynamic\t%d\nConstant\t%d\nInstant\t%d\nSpecial\t%d\nHaunts\t%d\nZeroBonus\t%d\nTrapImages\t%d\nHazardImages\t%d\nDecoded\t%d\nReferences\t%d\nReprints\t%d\nMatchedInline\t%d\nMissingSourceInline\t%d\nPreservedFields\t%d\n"),
  Traps,Hazards,Sources.Num(),OtherSources,Memberships,Ratings,Multi,Triggers,Effects,Countermeasures,Initiatives,Notes,Active,Dynamic,Constant,Instant,Special,Haunts,Zero,TrapImages,HazardImages,Decoded,Refs,Reprints,Matched,Omitted,Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/TrapsHazardsAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 const auto Plain=Session->LoadSelection(Root,NS,false).Status;
 TestTrue(TEXT("Primary only"),Plain==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==110&&Changes==2);
 return !HasAnyErrors();
}
#endif
