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
#include "Subsystems/Homecrafts/Dnd5eEditorHomecraftDatasetSubsystem.h"
#include "Homecrafts/Dnd5eHomecraftLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eHomecraftSnapshotTest,"Dnd5e.Homecrafts.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eHomecraftSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eHomecraftsRoot="),Root)) { AddInfo(TEXT("No local homecrafts root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eHomecraftsArtworkRoot="),ArtRoot);
 const FString NS=TEXT("homecraft-audit");
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorHomecraftDatasetSubsystem> Session(NewObject<UDnd5eEditorHomecraftDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Homecrafts.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,EDnd5eHomecraftLevel::Unspecified);
 int32 Sizes=0,Heights=0,Named=0,Diameters=0,Images=0,Decoded=0,Items=0,Creatures=0,References=0;
 TSet<FString> Sources,Files,Designers;
 const auto Decode=[&](const FDnd5eMediaReference& Media)
 {
  if (Files.Contains(Media.RelativePath)) { return; }
  Files.Add(Media.RelativePath);
  if (!bArtwork) { return; }
  if (Files.Num()%50==0) { CollectGarbage(RF_NoFlags); }
  const auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,ArtRoot,320);
  if (TestTrue(*Media.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
 };
 for (const auto& Id:Ids)
 {
  FDnd5eHomecraftRecord R;
  if (!TestTrue(TEXT("Pattern lookup"),Catalog->TryGetRecord(Id,R))) { return false; }
  Sources.Add(R.Identity.SourceId);
  for (const auto& Designer:R.Designers) { Designers.Add(Designer); }
  TestTrue(*R.Identity.Name,R.PreservedFields.IsEmpty()&&R.bHasSupplementaryContent&&
   !R.SupplementaryContent.Entries.IsEmpty()&&!R.SupplementaryContent.Images.IsEmpty());
  Sizes+=R.Sizes.Num();
  for (const auto& Size:R.Sizes) { Heights+=Size.Height.Millimeters>0; }
  for (const auto& Group:R.Hooks) { Named+=!Group.Name.IsEmpty();Diameters+=Group.Millimeters.Num(); }
  for (const auto* Blocks:{&R.Yarn,&R.Notions,&R.Gauge,&R.Abbreviations,&R.Stitches,&R.Notes,&R.Instructions,&R.Finishing,&R.SupplementaryContent.Entries})
  {
   if (Blocks->IsEmpty()) { continue; }
   const FString Body=Dnd5eBrowserText::FormatDescription(*Blocks).ToString();
   TestTrue(*R.Identity.Name,!Body.IsEmpty()&&!Body.Contains(TEXT("{@"))&&!Body.Contains(TEXT("[See typed details]")));
  }
  for (const auto& Block:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent Image;
   ++Images;
   if (TestTrue(TEXT("Typed art"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { Decode(Image.Resource); }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;
  TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*R.Identity.Name,UDnd5eHomecraftLibrary::CollectHomecraftReferences(R,Links,Issues)&&Issues.IsEmpty());
  References+=Links.Num();
  for (const auto& Link:Links)
  {
   Items+=Link.ContentPath.StartsWith(TEXT("/RelatedItems/"));
   Creatures+=Link.ContentPath.StartsWith(TEXT("/RelatedCreatures/"));
  }
 }
 TestTrue(TEXT("Publications and designers"),Ids.Num()==20&&Sources.Num()==1&&Designers.Num()==4);
 TestTrue(TEXT("Difficulty levels"),Catalog->QueryIds(NS,EDnd5eHomecraftLevel::Beginner).Num()==7&&
  Catalog->QueryIds(NS,EDnd5eHomecraftLevel::Intermediate).Num()==11&&Catalog->QueryIds(NS,EDnd5eHomecraftLevel::Advanced).Num()==2);
 TestTrue(TEXT("Dimensions and hooks"),Sizes==20&&Heights==19&&Named==2&&Diameters==23);
 TestTrue(TEXT("Related records"),Items==9&&Creatures==8);
 TestTrue(TEXT("Artwork coverage"),Images==104&&Files.Num()==104&&(!bArtwork||Decoded==104));
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};

 ReportValue(TEXT("Patterns"),Ids.Num());
 ReportValue(TEXT("Designers"),Designers.Num());
 ReportValue(TEXT("Sizes"),Sizes);
 ReportValue(TEXT("Heights"),Heights);
 ReportValue(TEXT("NamedHookGroups"),Named);
 ReportValue(TEXT("HookDiameters"),Diameters);
 ReportValue(TEXT("RelatedItems"),Items);
 ReportValue(TEXT("RelatedCreatures"),Creatures);
 ReportValue(TEXT("References"),References);
 ReportValue(TEXT("Images"),Images);
 ReportValue(TEXT("Decoded"),Decoded);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/HomecraftAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
