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
#include "Subsystems/Deities/Dnd5eEditorDeityDatasetSubsystem.h"
#include "Deities/Dnd5eDeityLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Publications/Dnd5ePublicationArtwork.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeitySnapshotTest,"Dnd5e.Deities.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeitySnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eDeitiesRoot="),Root)) { AddInfo(TEXT("No local deities root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eDeitiesArtworkRoot="),ArtRoot);
 const FString NS=TEXT("deity-audit");
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorDeityDatasetSubsystem> Session(NewObject<UDnd5eEditorDeityDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,Root);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Deities.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 auto* Rewards=Session->GetRewardCatalog();
 if (!TestNotNull(TEXT("Reward catalog"),Rewards)) { return false; }
 const auto Ids=Catalog->QueryIds(NS);
 int32 Aligned=0,Domains=0,Symbols=0,SymbolImages=0,Plates=0,Decoded=0,Aliases=0,ReprintAliases=0,Related=0,Pages=0;
 int32 Copies=0,Extensions=0,SourceLinks=0,Citations=0,Piety=0,Links=0,Gifts=0,Descriptions=0,Unknown=0,Named=0,Provinces=0,Groups=0,Planes=0,Worshipers=0;
 TSet<FString> Sources,Pantheons,Files,DomainNames;
 TSet<FDnd5eRecordId> DistinctGifts;
 const auto Decode=[&](const FDnd5eMediaReference& Media)
 {
  if (Files.Contains(Media.RelativePath)) { return; }
  Files.Add(Media.RelativePath);
  if (!bArtwork) { return; }
  if (Files.Num()%50==0) { CollectGarbage(RF_NoFlags); }
  const auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,ArtRoot,320);
  if (TestTrue(*Media.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
 };
 const auto Preview=[&](const TArray<FDnd5eContentBlock>& Blocks,const FString& Pointer)
 {
  if (Blocks.IsEmpty()) { return; }
  const auto Value=Dnd5eBrowserText::FormatDescription(Blocks).ToString();
  TestTrue(*Pointer,!Value.IsEmpty()&&!Value.Contains(TEXT("{@"))&&!Value.Contains(TEXT("[See typed details]"))&&!Value.Contains(TEXT("[Annotation]")));
 };
 for (const auto& Id:Ids)
 {
  FDnd5eDeityRecord R;
  if (!TestTrue(TEXT("ID round trip"),Catalog->TryGetRecord(Id,R)&&R.Header.RecordId==Id)) { continue; }
  TArray<FDnd5eRecordId> Candidates;
  TestTrue(TEXT("Exact selector"),Catalog->MatchSelector(NS,R.Identity,Candidates)==Match::Matched&&Candidates.Num()==1&&Candidates[0]==Id);
  Sources.Add(R.Identity.SourceId);Pantheons.Add(UDnd5eDeityLibrary::GetPantheon(R.Identity));Unknown+=R.PreservedFields.Num();
  Pages+=R.Header.Provenance[0].Page.Number>0;Aliases+=R.Header.Aliases.Num();Citations+=R.AdditionalSources.Num();
  ReprintAliases+=!R.ReprintAlias.IsEmpty();Related+=Catalog->FindRelatedPrintings(Id).Num();
  Named+=!R.Title.IsEmpty();Provinces+=!R.Province.IsEmpty();Groups+=!R.Category.IsEmpty();Planes+=!R.Plane.IsEmpty();Worshipers+=!R.Worshipers.IsEmpty();
  Aligned+=!R.Alignment.IsEmpty();Domains+=R.Domains.Num();
  for (const auto& Domain:R.Domains) { DomainNames.Add(Domain); }
  if (R.CopySource.Category.IsValid())
  {
   ++Copies;
   TestTrue(TEXT("Child inherits parent facts"),R.Header.Provenance.Num()==2&&!R.Domains.IsEmpty()&&!R.Symbol.IsEmpty()&&!R.Alignment.IsEmpty());
  }
  Extensions+=R.ExtensionOf.Category.IsValid();
  Descriptions+=!R.Description.IsEmpty();Preview(R.Description,R.Header.DisplayName);
  if (!R.Symbol.IsEmpty())
  {
   ++Symbols;const FString Symbol=Dnd5eBrowserText::FormatInlines(R.Symbol);
   TestTrue(TEXT("Readable symbol"),!Symbol.IsEmpty()&&!Symbol.Contains(TEXT("{@")));
  }
  TArray<FDnd5eContentBlock> Images;
  Dnd5ePublicationArtwork::Illustrations(R.Description,Images);Plates+=Images.Num();
  if (R.SymbolImage.Kind.IsValid()) { ++SymbolImages;Images.Add(R.SymbolImage); }
  for (const auto& Block:Images)
  {
   FDnd5eImageContent Image;
   if (TestTrue(TEXT("Typed art"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { Decode(Image.Resource); }
  }
  TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*(R.Header.DisplayName+TEXT(" links")),UDnd5eDeityLibrary::CollectDeityReferences(R,Refs,Issues)&&Issues.IsEmpty());
  Links+=Refs.Num();int32 Personal=0;
  for (const auto& Link:Refs)
  {
   const auto& Ref=Link.Reference;
   if (Ref.TargetSelector.Category==Dnd5e::Category::Deity)
   {
    FDnd5eDeityRecord Target;
    if (TestTrue(TEXT("Source relationship resolves"),Catalog->ResolveReference(NS,Ref,Target,Candidates)==Match::Matched)) { ++SourceLinks; }
   }
   if (Ref.TargetSelector.Category==Dnd5e::Category::Reward)
   {
    FDnd5eReward Reward;
    if (TestTrue(TEXT("Piety reward resolves"),Rewards->ResolveReference(NS,Ref,Reward,Candidates)==Match::Matched))
    { ++Gifts;++Personal;DistinctGifts.Add(Reward.Header.RecordId); }
   }
  }
  if (R.Piety==EDnd5eDataAvailability::Present) { ++Piety;TestEqual(TEXT("Rewards per piety track"),Personal,4); }
 }
 TestTrue(TEXT("Publications and fields"),Ids.Num()==563&&Sources.Num()==13&&Pantheons.Num()==23&&Unknown==0&&Pages==563);
 TestTrue(TEXT("Descriptive fields"),Named==432&&Provinces==153&&Groups==175&&Planes==69&&Worshipers==69&&Symbols==502&&Descriptions==216);
 TestTrue(TEXT("Alignment and domains"),Aligned==469&&Domains==778&&DomainNames.Num()==15);
 TestTrue(TEXT("Links and citations"),Aliases==224&&Citations==65&&ReprintAliases==22&&Related==586&&Links==192&&Copies==6&&Extensions==6&&SourceLinks==12);
 TestTrue(TEXT("Piety tracks"),Piety==15&&Gifts==60&&DistinctGifts.Num()==60);
 TestTrue(TEXT("Image coverage"),SymbolImages==158&&Plates==15&&Files.Num()==148&&(!bArtwork||Decoded==148));
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};
 ReportValue(TEXT("Deities"),Ids.Num());ReportValue(TEXT("Pantheons"),Pantheons.Num());ReportValue(TEXT("Publications"),Sources.Num());
 ReportValue(TEXT("Pages"),Pages);ReportValue(TEXT("Titles"),Named);ReportValue(TEXT("Lore"),Descriptions);ReportValue(TEXT("Symbols"),Symbols);
 ReportValue(TEXT("Alignments"),Aligned);ReportValue(TEXT("Domains"),Domains);ReportValue(TEXT("Aliases"),Aliases);ReportValue(TEXT("AdditionalSources"),Citations);
 ReportValue(TEXT("CopySources"),Copies);ReportValue(TEXT("Extensions"),Extensions);ReportValue(TEXT("ReprintAliases"),ReprintAliases);
 ReportValue(TEXT("RelatedPrintings"),Related);ReportValue(TEXT("References"),Links);ReportValue(TEXT("SourceLinks"),SourceLinks);
 ReportValue(TEXT("Piety"),Piety);ReportValue(TEXT("Rewards"),Gifts);ReportValue(TEXT("SymbolImages"),SymbolImages);
 ReportValue(TEXT("Illustrations"),Plates);ReportValue(TEXT("DistinctFiles"),Files.Num());ReportValue(TEXT("Decoded"),Decoded);ReportValue(TEXT("PreservedFields"),Unknown);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/DeityAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const FString Missing=FPaths::Combine(Root,TEXT("missing-directory"));
 const auto RewardFailure=Session->LoadSelection(Root,NS,Missing).Status;
 TestTrue(TEXT("Reward failure keeps both catalogs"),RewardFailure==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Session->GetRewardCatalog()==Rewards&&Changes==1);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
