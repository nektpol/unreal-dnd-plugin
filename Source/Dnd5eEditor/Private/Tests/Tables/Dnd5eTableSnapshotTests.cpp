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
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Tables/Dnd5eTableLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"
#include "Content/Dnd5eTablePresentation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTableSnapshotTest,"Dnd5e.Tables.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTableSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eTablesRoot="),Root)) { AddInfo(TEXT("No local tables root supplied."));return true; }
 const FString NS=TEXT("table-audit");
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorTableDatasetSubsystem> Session(NewObject<UDnd5eEditorTableDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error)
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,EDnd5eTableKind::Unspecified);
 FString ArtRoot;
 const bool bArt=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eTablesArtworkRoot="),ArtRoot);
 int32 Indented=0,Skewed=0,BoldColumns=0;
 int32 Pictures=0,Decoded=0,Opaque=0;
 int32 TableRows=0,GroupRows=0,Members=0,Cells=0,Rolls=0,Chapters=0,Paths=0,Bands=0;
 int32 Reprints=0,Resolved=0,Links=0,Matched=0,MissingSource=0,Missing=0,References=0,Unsupported=0,Extensions=0;
 TSet<FString> Sources;
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata"))
  {
   if (++Unsupported<=20) { AddInfo(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
  }
 }
 for (const auto& Id:Ids)
 {
  FDnd5eTableRecord R;
  if (!TestTrue(TEXT("Catalog lookup"),Catalog->TryGetRecord(Id,R))) { return false; }
  Sources.Add(R.Identity.SourceId);
  Chapters+=R.Chapter.Index>=0;
  Extensions+=R.PreservedFields.Num();
  for (const auto& M:R.Tables)
  {
   const auto* Grid=M.Content.Payload.GetPtr<FDnd5eTableContent>();
   if (!TestTrue(*R.Identity.Name,Grid&&!Grid->Rows.IsEmpty())) { return false; }
   if (R.Kind==EDnd5eTableKind::Group) { ++Members;GroupRows+=Grid->Rows.Num(); }
   else { TableRows+=Grid->Rows.Num(); }
   Paths+=M.Path.Num();
   Bands+=Grid->HeaderRows.Num()>1;
   for (const auto& Column:Grid->Columns) { BoldColumns+=Column.Presentation.HasTagExact(Dnd5e::Content::Formatting::Bold); }
   for (const auto& Header:Grid->HeaderRows)
   {
    for (const auto& Cell:Header.Cells) { Skewed+=Cell.Presentation.HasTagExact(Dnd5e::Content::Presentation::SkewHeader); }
   }
   for (const auto& Row:Grid->Rows)
   {
    Indented+=Row.Presentation.HasTagExact(Dnd5e::Content::Presentation::IndentFirstCell);
    Cells+=Row.Cells.Num();
    for (const auto& Cell:Row.Cells)
    {
     Rolls+=Cell.bHasRollRange;
     for (const auto& Block:Cell.Blocks)
     {
      const auto* Image=Block.Payload.GetPtr<FDnd5eImageContent>();
      if (!Image) { continue; }
      ++Pictures;
      if (!bArt) { continue; }
      const auto Artwork=Dnd5eBrowserArtwork::LoadLocal(Image->Resource,ArtRoot,320);
      if (TestTrue(*Image->Resource.RelativePath,Artwork.IsValid()&&Artwork->Texture.IsValid()&&Artwork->Texture->GetSizeX()>0)) { ++Decoded; }
     }
    }
   }
  }
  TArray<FDnd5eContentReferenceOccurrence> Found;
  TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*R.Identity.Name,UDnd5eTableLibrary::CollectTableReferences(R,Found,Issues));
  for (const auto& Issue:Issues)
  {
   if (Issue.Code==TEXT("Dnd5e.Content.References.OpaqueFallback")) { ++Opaque; }
   else { AddError(Issue.Message); }
  }
  References+=Found.Num();
  for (const auto& Link:Found)
  {
   const auto& Ref=Link.Reference;
   if (Ref.TargetSelector.Category!=Dnd5e::Category::Table) { continue; }
   const bool bReprint=Link.ContentPath.StartsWith(TEXT("/Reprints/"));
   if (bReprint) { ++Reprints; }
   else { ++Links; }
   FDnd5eTableRecord Target;
   TArray<FDnd5eRecordId> Candidates;
   const auto Status=Catalog->ResolveReference(NS,Ref,Target,Candidates);
   if (Status==Match::Matched)
   {
    if (bReprint) { ++Resolved; }
    else { ++Matched; }
    TestTrue(TEXT("Qualified identity"),Candidates.Num()==1&&Target.Header.RecordId==Candidates[0]);
   }
   else if (Status==Match::MissingSource) { ++MissingSource; }
   else if (Status==Match::NoMatch) { ++Missing; }
   else { AddError(TEXT("Unexpected table resolution status for ")+R.Identity.Name); }
  }
 }
 TestTrue(TEXT("Catalog counts"),Ids.Num()==2412&&Sources.Num()==63&&Extensions==0);
 TestTrue(TEXT("Kinds"),Catalog->QueryIds(NS,EDnd5eTableKind::Table).Num()==2390&&Catalog->QueryIds(NS,EDnd5eTableKind::Group).Num()==22);
 TestTrue(TEXT("Standalone coverage"),TableRows==26842&&Chapters==2212&&Bands==10);
 TestTrue(TEXT("Group coverage"),Members==92&&GroupRows==1056&&Paths==60);
 TestTrue(TEXT("Typed table cells"),Cells==65823&&Rolls==180);
 TestTrue(TEXT("Known presentation"),Indented==273&&Skewed==11&&BoldColumns==1);
 TestTrue(TEXT("All Content typed"),Opaque==0&&Unsupported==3&&References==14037);
 TestTrue(TEXT("Table artwork"),Pictures==9&&(!bArt||Decoded==9));
 TestTrue(TEXT("Reprints"),Reprints==71&&Resolved==71);
 TestTrue(TEXT("Table links"),Links==143&&Matched==22&&MissingSource==121&&Missing==0);
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};

 ReportValue(TEXT("Indented"),Indented);
 ReportValue(TEXT("Skewed"),Skewed);
 ReportValue(TEXT("BoldColumns"),BoldColumns);
 ReportValue(TEXT("Images"),Pictures);
 ReportValue(TEXT("Decoded"),Decoded);
 ReportValue(TEXT("Opaque"),Opaque);
 ReportValue(TEXT("TableRows"),TableRows);
 ReportValue(TEXT("GroupRows"),GroupRows);
 ReportValue(TEXT("Members"),Members);
 ReportValue(TEXT("Cells"),Cells);
 ReportValue(TEXT("Rolls"),Rolls);
 ReportValue(TEXT("Chapters"),Chapters);
 ReportValue(TEXT("Paths"),Paths);
 ReportValue(TEXT("Bands"),Bands);
 ReportValue(TEXT("Reprints"),Reprints);
 ReportValue(TEXT("Resolved"),Resolved);
 ReportValue(TEXT("References"),References);
 ReportValue(TEXT("Links"),Links);
 ReportValue(TEXT("Matched"),Matched);
 ReportValue(TEXT("MissingSource"),MissingSource);
 ReportValue(TEXT("Missing"),Missing);
 ReportValue(TEXT("Unsupported"),Unsupported);
 ReportValue(TEXT("Extensions"),Extensions);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/TableAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
