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
#include "Subsystems/Volume/Dnd5eEditorVolumeDatasetSubsystem.h"
#include "Dnd5eTags.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Volume/Dnd5eVolumeLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVolumeSnapshotTest,"Dnd5e.Volume.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVolumeSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eVolumeRoot="),Root)) { AddInfo(TEXT("No local volume root supplied."));return true; }
 const FString NS=TEXT("volume-audit");
 TStrongObjectPtr<UDnd5eEditorVolumeDatasetSubsystem> Session(NewObject<UDnd5eEditorVolumeDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error)
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS);
 int32 Books=0,Adventures=0,ChapterCount=0,Headings=0,Located=0,LocatedOutsideChapter=0,Nodes=0,Images=0,Maps=0,Player=0,Regions=0,Hits=0;
 int32 Anchors=0,Parents=0,FoundParents=0,Links=0,Resolved=0;
 FString Missing=TEXT("body_file\tchapter_index\theading_index\n");
 FString Destinations=TEXT("body_file\tchapter_index\theading_index\ttarget_body_file\ttarget_chapter_index\ttarget_pointer\n");
 FString ArtRoot;
 FParse::Value(FCommandLine::Get(),TEXT("Dnd5eVolumeArtRoot="),ArtRoot);
 int32 Local=0,Decoded=0;
 TSet<FString> Samples;
 for (const auto& Id:Ids)
 {
  const auto* R=Catalog->FindRecord(Id);
  if (!R) { AddError(TEXT("Missing volume."));return false; }
  const bool bBook=Id.Category==Dnd5e::Document::Kind::Book;
  Books+=bBook;
  Adventures+=!bBook;
  FDnd5eRecordId Found;
  TestTrue(TEXT("By document code"),Catalog->FindDocument(NS,Id.Category,R->DocumentId,Found)&&Found==Id);
  ChapterCount+=R->Chapters.Num();
  const auto AuditMedia=[&](const FDnd5eMediaReference& Ref,const FString& Sample)
  {
   if (ArtRoot.IsEmpty()) { return; }
   if (IFileManager::Get().FileExists(*FPaths::Combine(ArtRoot,Ref.RelativePath)))
   {
    ++Local;
    if (!Samples.Contains(Sample)&&Dnd5eBrowserArtwork::LoadLocal(Ref,ArtRoot,192).IsValid())
    { Samples.Add(Sample);++Decoded; }
   }
  };
  AuditMedia(R->Cover,TEXT("Cover"));
  for (int32 I=0;I<R->Chapters.Num();++I)
  {
   const auto& C=R->Chapters[I];
   Headings+=C.Headings.Num();
   Nodes+=C.Nodes.Num();
   Images+=C.Images.Num();
   for (int32 Heading=0;Heading<C.Headings.Num();++Heading)
   {
    FDnd5eVolumeLocation Target;
    if (Catalog->FindIndexHeading(Id,I,Heading,Target))
    {
     ++Located;
     LocatedOutsideChapter+=Target.RecordId!=Id||Target.ChapterIndex!=I;
     const auto* TargetRecord=Catalog->FindRecord(Target.RecordId);
     if (!TargetRecord||!TargetRecord->Chapters.IsValidIndex(Target.ChapterIndex)||
         !TargetRecord->Chapters[Target.ChapterIndex].Nodes.IsValidIndex(Target.NodeIndex))
     { AddError(TEXT("Index heading returned an invalid navigation target."));return false; }
     const auto& Node=TargetRecord->Chapters[Target.ChapterIndex].Nodes[Target.NodeIndex];
     Destinations+=FString::Printf(TEXT("%s\t%d\t%d\t%s\t%d\t%s\n"),
      *R->BodyFile,I,Heading,*TargetRecord->BodyFile,Target.ChapterIndex,*Node.JsonPointer);
    }
    else { Missing+=FString::Printf(TEXT("%s\t%d\t%d\n"),*R->BodyFile,I,Heading); }
   }
   for (int32 J=0;J<C.Nodes.Num();++J)
   {
    const auto& N=C.Nodes[J];
    if (N.Anchor.IsEmpty()) { continue; }
    ++Anchors;
    FDnd5eVolumeLocation Destination;
    if (!Catalog->FindArea(Id,N.Anchor,Destination)||Destination.ChapterIndex!=I||Destination.NodeIndex!=J)
    { AddError(TEXT("Anchor lookup failed at ")+N.JsonPointer);return false; }
   }
   for (const auto& Link:C.Links)
   {
    ++Links;
    FDnd5eVolumeLocation Destination;
    Resolved+=Catalog->FollowLink(Id,Link,Destination);
   }
   for (int32 J=0;J<C.Images.Num();++J)
   {
    const auto& Pic=C.Images[J];
    const bool bMap=UDnd5eVolumeLibrary::IsVolumeMap(Pic);
    Maps+=bMap;
    Player+=Pic.ImageType==TEXT("mapPlayer");
    AuditMedia(Pic.Resource,bMap?(Pic.ImageType==TEXT("mapPlayer")?TEXT("Player"):TEXT("Map")):TEXT("Image"));
    if (!Pic.ParentId.IsEmpty())
    {
     ++Parents;
     FDnd5eVolumeLocation Parent;
     FoundParents+=Catalog->FindMapParent(Id,I,J,Parent);
    }
    for (const auto& Region:Pic.Regions)
    {
     ++Regions;
     FDnd5eVolumeLocation Area;
     Hits+=Catalog->FindArea(Id,Region.Area,Area);
    }
   }
  }
 }
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};

 ReportValue(TEXT("Books"),Books); TestEqual(TEXT("Books"),Books,67);
 ReportValue(TEXT("Adventures"),Adventures); TestEqual(TEXT("Adventures"),Adventures,102);
 ReportValue(TEXT("ChapterCount"),ChapterCount); TestEqual(TEXT("ChapterCount"),ChapterCount,1224);
 ReportValue(TEXT("Headings"),Headings); TestEqual(TEXT("Headings"),Headings,15141);
 ReportValue(TEXT("Images"),Images); TestEqual(TEXT("Images"),Images,8754);
 ReportValue(TEXT("Maps"),Maps); TestEqual(TEXT("Maps"),Maps,2270);
 ReportValue(TEXT("Player"),Player); TestEqual(TEXT("Player"),Player,968);
 ReportValue(TEXT("Regions"),Regions); TestEqual(TEXT("Regions"),Regions,11012);
 ReportValue(TEXT("Anchors"),Anchors); TestEqual(TEXT("Anchors"),Anchors,68564);
 ReportValue(TEXT("Parents"),Parents); TestEqual(TEXT("Parents"),Parents,983);
 ReportValue(TEXT("Nodes"),Nodes);
 ReportValue(TEXT("Located"),Located);
 ReportValue(TEXT("LocatedOutsideChapter"),LocatedOutsideChapter);
 TestEqual(TEXT("Published headings with verified destinations"),Located,15106);
 TestEqual(TEXT("Explicit redirect and matching chapter destinations"),LocatedOutsideChapter,32);
 ReportValue(TEXT("Hits"),Hits);
 ReportValue(TEXT("FoundParents"),FoundParents);
 ReportValue(TEXT("Links"),Links);
 ReportValue(TEXT("Resolved"),Resolved);
 ReportValue(TEXT("Local"),Local);
 ReportValue(TEXT("Decoded"),Decoded);
 TestEqual(TEXT("Every map region resolves"),Hits,Regions);
 TestEqual(TEXT("Every map parent resolves"),FoundParents,Parents);
 if (!ArtRoot.IsEmpty()) { TestEqual(TEXT("Decode cover, illustration, player and GM examples"),Decoded,4); }
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/VolumeAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write heading destination positions"),FFileHelper::SaveStringToFile(Destinations,*FPaths::Combine(Dir,TEXT("heading-destinations.tsv"))));
 TestTrue(TEXT("Write unlocated heading positions"),FFileHelper::SaveStringToFile(Missing,*FPaths::Combine(Dir,TEXT("unlocated-headings.tsv"))));
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
