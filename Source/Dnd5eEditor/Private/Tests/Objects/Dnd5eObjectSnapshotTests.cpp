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
#include "Subsystems/Objects/Dnd5eEditorObjectDatasetSubsystem.h"
#include "Objects/Dnd5eObjectLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eObjectSnapshotTest,"Dnd5e.Objects.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eObjectSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eObjectsRoot="),Root)) { AddInfo(TEXT("No local Objects data directory supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eObjectsArtworkRoot="),ArtRoot);
 const FString NS=TEXT("object-audit");
 using Kind=EDnd5eObjectKind;
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorObjectDatasetSubsystem> Session(NewObject<UDnd5eEditorObjectDatasetSubsystem>());
 TStrongObjectPtr<UDnd5eObjectCatalogObject> Check(NewObject<UDnd5eObjectCatalogObject>());
 const auto Joined=UDnd5eJsonObjectLibrary::LoadCatalog(Check.Get(),Root,NS,true);
 TestTrue(TEXT("Ten exact matches and one shared source-only row"),Joined.Status==EDnd5eJsonReadStatus::Success&&
  Joined.SupplementsAttached==10&&Joined.UnmatchedSupplements==1);
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Objects.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Objects published"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 TestTrue(TEXT("All kinds"),Ids.Num()==37&&Catalog->QueryIds(NS,Kind::Generic).Num()==1&&Catalog->QueryIds(NS,Kind::SiegeWeapon).Num()==26&&
  Catalog->QueryIds(NS,Kind::Other).Num()==10);
 int32 Variable=0,SpecialAC=0,SpecialHP=0,Npc=0,Abilities=0,Speed=0,Descriptions=0,Actions=0,Attacks=0,Melee=0;
 int32 Extras=0,Copies=0,Images=0,Tokens=0,Alternate=0,Custom=0,Decoded=0,Preserved=0,Refs=0,Reprints=0;
 TSet<FString> Files,Sources;
 int32 Documents=0,QuickReferences=0;
 const auto CheckLinks=[&](auto&& Self,const TArray<FDnd5eContentBlock>& Blocks)->void
 {
  for (const auto& Block:Blocks)
  {
   if (const auto* P=Block.Payload.GetPtr<FDnd5eParagraphContent>())
   {
    for (const auto& Inline:P->Inlines)
    {
     if (const auto* D=Inline.Payload.GetPtr<FDnd5eDocumentLinkContent>())
     { TestTrue(TEXT("Document ID and label"),!D->DocumentId.IsEmpty()&&!D->Display.IsEmpty());++Documents; }
     if (const auto* Q=Inline.Payload.GetPtr<FDnd5eQuickReferenceContent>())
     { TestTrue(TEXT("Quick reference target"),!Q->Name.IsEmpty());++QuickReferences; }
    }
   }
   if (const auto* X=Block.Payload.GetPtr<FDnd5eSectionContent>()) { Self(Self,X->Blocks); }
   if (const auto* L=Block.Payload.GetPtr<FDnd5eListContent>()) { for (const auto& Item:L->Items) { Self(Self,Item.Blocks); } }
  }
 };
 const auto CheckArt=[&](const FDnd5eMediaReference& Resource)
 {
  TestTrue(TEXT("Local artwork"),Resource.Kind==EDnd5eMediaReferenceKind::DatasetRelative);
  if (Files.Contains(Resource.RelativePath)) { return; }
  Files.Add(Resource.RelativePath);
  if (!bArtwork) { return; }
  const auto Art=Dnd5eBrowserArtwork::LoadLocal(Resource,ArtRoot,320);
  if (TestTrue(*Resource.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
 };
 const auto Preview=[&](const TArray<FDnd5eContentBlock>& Blocks)
 {
  if (Blocks.IsEmpty()) { return; }
  const auto Value=Dnd5eBrowserText::FormatDescription(Blocks).ToString();
  TestTrue(*Value.Left(64),!Value.IsEmpty()&&!Value.Contains(TEXT("{@"))&&!Value.Contains(TEXT("[See typed details]"))&&!Value.Contains(TEXT("[Annotation]")));
 };
 for (const auto& Id:Ids)
 {
  FDnd5eObjectRecord R;
  if (!TestTrue(TEXT("ID round trip"),Catalog->TryGetRecord(Id,R)&&R.Header.RecordId==Id)) { continue; }
  Sources.Add(R.Identity.SourceId);Preserved+=R.PreservedFields.Num();
  Variable+=R.bVariableSize;SpecialAC+=!R.ArmorClass.bHasValue;SpecialHP+=!R.HitPoints.bHasValue;Npc+=R.bIsNpc;
  Abilities+=R.Abilities.Num();Speed+=R.Speeds.Num();Descriptions+=!R.Description.IsEmpty();Actions+=R.Actions.Num();
  Preview(R.Description);CheckLinks(CheckLinks,R.Description);
  for (const auto& A:R.Actions)
  {
   Attacks+=A.AttackMode.IsValid();Melee+=A.AttackMode==Dnd5e::Attack::Mode::Melee;
   Preview(A.Description);Preview(A.AttackEntries);Preview(A.HitEntries);
  }
  Extras+=R.bHasSupplementaryContent;Copies+=R.Header.Provenance.Num()==3;
  TestTrue(TEXT("Art hint and attachment agree"),(R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)==R.bHasSupplementaryContent);
  for (const auto& Block:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent Image;
   if (TestTrue(TEXT("Object image"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { ++Images;CheckArt(Image.Resource); }
  }
  if (R.Token.Kind!=EDnd5eMediaReferenceKind::Unspecified) { ++Tokens;CheckArt(R.Token); }
  for (const auto& Alt:R.AlternateTokens) { ++Alternate;CheckArt(Alt); }
  Custom+=R.bCustomToken;TestTrue(TEXT("Token credits retained"),R.bCustomToken==!R.TokenCredit.IsEmpty());
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Complete typed traversal"),UDnd5eObjectLibrary::CollectObjectReferences(R,Links,Issues)&&Issues.IsEmpty());
  Refs+=Links.Num();
  for (const auto& Link:Links)
  {
   if (!Link.ContentPath.StartsWith(TEXT("/ReprintSelectors/"))) { continue; }
   FDnd5eObjectRecord Target;TArray<FDnd5eRecordId> Candidates;
   if (TestTrue(TEXT("Published reprint resolves"),Link.Reference.bHasTargetRecordId&&
       Catalog->ResolveReference(NS,Link.Reference,Target,Candidates)==Match::Matched&&Target.Header.RecordId!=Id)) { ++Reprints; }
  }
 }
 TestTrue(TEXT("Variable stats and partial scores"),Sources.Num()==12&&Variable==1&&SpecialAC==1&&SpecialHP==5&&Npc==3&&Abilities==33&&Speed==5);
 TestTrue(TEXT("Named actions and structured attacks"),Descriptions==34&&Actions==30&&Attacks==7&&Melee==2);
 TestTrue(TEXT("Shared source-only supplement and tokens"),Extras==10&&Copies==3&&Images==13&&Tokens==37&&Alternate==6&&Custom==16);
 TestTrue(TEXT("All local files when requested"),Files.Num()==50&&(!bArtwork||Decoded==50));
 TestEqual(TEXT("Qualified reprints"),Reprints,7);
 TestEqual(TEXT("Record references including reprints"),Refs,54);
 TestEqual(TEXT("Book and adventure links"),Documents,4);
 TestEqual(TEXT("Quick references"),QuickReferences,2);
 TestEqual(TEXT("All primary fields modeled"),Preserved,0);
 const FString Report=FString::Printf(TEXT("Metric\tCount\nObjects\t%d\nPublications\t%d\nSpecialAC\t%d\nSpecialHP\t%d\nAbilities\t%d\nSpeeds\t%d\nDescriptions\t%d\nActions\t%d\nAttacks\t%d\nSupplementsAttached\t%d\nSourceOnly\t%d\nCopies\t%d\nImageUses\t%d\nTokens\t%d\nAlternateTokens\t%d\nUniqueFiles\t%d\nDecoded\t%d\nReferences\t%d\nDocumentLinks\t%d\nQuickReferences\t%d\nReprints\t%d\nPreservedFields\t%d\n"),
  Ids.Num(),Sources.Num(),SpecialAC,SpecialHP,Abilities,Speed,Descriptions,Actions,Attacks,Extras,Joined.UnmatchedSupplements,Copies,Images,Tokens,Alternate,Files.Num(),Decoded,Refs,Documents,QuickReferences,Reprints,Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/ObjectAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 const auto Plain=Session->LoadSelection(Root,NS,false).Status;
 TestTrue(TEXT("Primary only"),Plain==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==37&&Changes==2);
 return !HasAnyErrors();
}
#endif
