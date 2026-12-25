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
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Decks/Dnd5eDeckLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Publications/Dnd5ePublicationArtwork.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeckSnapshotTest,"Dnd5e.Decks.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeckSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eDecksRoot="),Root)) { AddInfo(TEXT("No local decks and cards root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eDecksArtworkRoot="),ArtRoot);
 const FString NS=TEXT("deck-audit");
 using Kind=EDnd5eDeckKind;
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorDeckDatasetSubsystem> Session(NewObject<UDnd5eEditorDeckDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Decks.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 const int32 DeckCount=Catalog->QueryIds(NS,Kind::Deck).Num(),CardCount=Catalog->QueryIds(NS,Kind::Card).Num();
 TestTrue(TEXT("Catalog size"),Ids.Num()==800&&DeckCount==35&&CardCount==765);
 int32 Slots=0,Cards=0,Replace=0,Copies=0,Unlisted=0,Defaulted=0,Spreads=0,Positions=0,Outcomes=0,Headers=0;
 int32 Faces=0,DeckBacks=0,CardBacks=0,Illustrations=0,Decoded=0,Preserved=0,Reprints=0,Located=0,MissingSource=0;
 int32 Suits=0,Ranks=0,ValueNames=0,Aliases=0,Descriptions=0;
 TSet<FString> Sources,Files;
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
  FDnd5eDeckRecord R;
  if (!TestTrue(TEXT("ID round trip"),Catalog->TryGetRecord(Id,R)&&R.Header.RecordId==Id)) { continue; }
  Sources.Add(R.Identity.SourceId);Preserved+=R.PreservedFields.Num();
  Preview(R.Description,R.Header.DisplayName);
  if (R.Kind==Kind::Card)
  {
   Suits+=!R.Suit.IsEmpty();Ranks+=R.Value>=0;ValueNames+=!R.ValueName.IsEmpty();Aliases+=R.Header.Aliases.Num();
   Descriptions+=!R.Description.IsEmpty();Unlisted+=Catalog->FindContainingDecks(Id).IsEmpty();
  }
  else
  {
   Slots+=R.Cards.Num();Cards+=UDnd5eDeckLibrary::CountCards(R);
   if (R.Header.Provenance.Num()>1)
   {
    ++Copies;
    TestTrue(TEXT("Copy inherits description, membership and back"),R.Cards.Num()==13&&R.Back.Kind.IsValid()&&
     !R.Header.Provenance[0].Memberships.IsEmpty()&&R.Description.ContainsByPredicate([](const auto& Block)
     {return Block.Metadata.JsonPointer.Contains(TEXT("/_copy/_mod/entries/items"));}));
   }
   for (const auto& M:R.Cards)
   {
    TArray<FString> Parts;Replace+=M.bReplacement;Defaulted+=M.SourceUid.ParseIntoArray(Parts,TEXT("|"),false)==2;
    TestTrue(TEXT("Reverse membership"),Catalog->FindContainingDecks(M.CardId).Contains(Id));
   }
   Spreads+=R.Spreads.Num();
   for (const auto& Spread:R.Spreads)
   {
    Preview(Spread.Description,R.Header.DisplayName);Positions+=Spread.Positions.Num();
    Outcomes+=Spread.Outcomes.Num();Headers+=Spread.SeeAlso.Num();
    for (const auto& Position:Spread.Positions) { Outcomes+=Position.Outcomes.Num();Preview(Position.Description,R.Header.DisplayName); }
   }
  }
  TArray<FDnd5eContentBlock> Images;
  Dnd5ePublicationArtwork::Illustrations(R.Description,Images);Illustrations+=Images.Num();
  if (R.Face.Kind.IsValid()) { ++Faces;Images.Add(R.Face); }
  if (R.Back.Kind.IsValid()) { if (R.Kind==Kind::Deck) { ++DeckBacks; }else { ++CardBacks; }Images.Add(R.Back); }
  for (const auto& Block:Images)
  {
   FDnd5eImageContent Image;
   if (TestTrue(TEXT("Typed art"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { Decode(Image.Resource); }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*(R.Header.DisplayName+TEXT(" references")),UDnd5eDeckLibrary::CollectDeckReferences(R,Links,Issues)&&Issues.IsEmpty());
  for (const auto& D:Issues) { AddError(D.JsonPointer+TEXT(" ")+D.Message); }
  for (const auto& Link:Links)
  {
   const auto& Ref=Link.Reference;if (!Dnd5e::Decks::IsCategory(Ref.TargetSelector.Category)) { continue; }
   FDnd5eDeckRecord Target;TArray<FDnd5eRecordId> Candidates;
   const auto Status=Catalog->ResolveReference(NS,Ref,Target,Candidates);
   if (Link.ContentPath.StartsWith(TEXT("/ReprintSelectors/"))) { ++Reprints; }
   if (Status==Match::MissingSource) { ++MissingSource;TestTrue(TEXT("Only omitted sources"),!Ref.TargetSelector.bHasSource&&!Candidates.IsEmpty()); }
   else if (TestTrue(*(R.Header.DisplayName+TEXT(" ")+Link.ContentPath),Status==Match::Matched&&Candidates.Num()==1)) { ++Located; }
  }
 }
 TestTrue(TEXT("Physical counts and membership"),Slots==856&&Cards==864&&Replace==180&&Copies==2&&Defaulted==35&&Unlisted==2);
 TestTrue(TEXT("Spreads and outcomes"),Spreads==8&&Positions==28&&Outcomes==68&&Headers==8);
 TestTrue(TEXT("Card fields"),Suits==222&&Ranks==158&&ValueNames==65&&Aliases==6&&Descriptions==698);
 TestTrue(TEXT("Resolved links and source omissions"),Located==1129&&MissingSource==44);
 TestTrue(TEXT("Publication totals"),Sources.Num()==16&&Preserved==0&&Reprints==5);
 TestTrue(TEXT("Artwork totals"),Faces==765&&DeckBacks==30&&CardBacks==93&&Illustrations==1&&Files.Num()==700&&(!bArtwork||Decoded==700));
 const FString Report=FString::Printf(TEXT("Metric\tCount\nDecks\t%d\nCardDefinitions\t%d\nPublications\t%d\nSlots\t%d\nPhysicalCards\t%d\nReplacementSlots\t%d\nDefaultedMemberships\t%d\nUnlisted\t%d\nDeckCopies\t%d\nSpreads\t%d\nPositions\t%d\nOutcomes\t%d\nDocumentHeaders\t%d\nFaces\t%d\nDeckBacks\t%d\nCardBacks\t%d\nIllustrations\t%d\nDistinctFiles\t%d\nDecoded\t%d\nReprints\t%d\nLocated\t%d\nOmittedSource\t%d\nPreservedFields\t%d\n"),
  DeckCount,CardCount,Sources.Num(),Slots,Cards,Replace,Defaulted,Unlisted,Copies,Spreads,Positions,Outcomes,Headers,Faces,DeckBacks,CardBacks,Illustrations,Files.Num(),Decoded,Reprints,Located,MissingSource,Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/DeckAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
