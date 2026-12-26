// Developed by Neko Creative Technologies
#include "Catalog/Volume/Dnd5eVolumeCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"

#include "Volume/Dnd5eVolumeLibrary.h"

namespace Dnd5e::Volume
{
 static bool SafeMedia(const FDnd5eMediaReference& Media,bool bOptional=false)
 {
  if (bOptional&&Media.Kind==EDnd5eMediaReferenceKind::Unspecified) { return Media.RelativePath.IsEmpty()&&Media.Url.IsEmpty(); }
  return Media.Kind==EDnd5eMediaReferenceKind::DatasetRelative&&Media.Url.IsEmpty()&&Dnd5eMedia::IsDatasetRelativePath(Media.RelativePath);
 }

 static bool ValidChapters(const FDnd5eVolumeRecord& R)
 {
  if (R.DocumentId.TrimStartAndEnd().IsEmpty()||!SafeMedia(R.Cover)||R.Chapters.IsEmpty()||R.BodyFile.IsEmpty()) { return false; }
  for (const auto& Chapter:R.Chapters)
  {
   if (Chapter.Title.TrimStartAndEnd().IsEmpty()||Chapter.Nodes.IsEmpty()) { return false; }
   for (int32 I=0;I<Chapter.Nodes.Num();++I)
   {
    const auto& N=Chapter.Nodes[I];
    if (N.Parent>=I||N.Parent<INDEX_NONE||N.Depth!=(N.Parent<0?0:Chapter.Nodes[N.Parent].Depth+1)||
        N.Depth>64||N.ImageIndex<INDEX_NONE||(N.ImageIndex>=0&&!Chapter.Images.IsValidIndex(N.ImageIndex))) { return false; }
   }
   for (const auto& H:Chapter.Headings) { if (H.Text.IsEmpty()||(H.Node!=INDEX_NONE&&!Chapter.Nodes.IsValidIndex(H.Node))) { return false; } }
   for (const auto& Link:Chapter.Links) { if (!Chapter.Nodes.IsValidIndex(Link.Node)) { return false; } }
   for (int32 I=0;I<Chapter.Images.Num();++I)
   {
    const auto& Pic=Chapter.Images[I];
    if (!SafeMedia(Pic.Resource)||!SafeMedia(Pic.Thumbnail,true)||Pic.Width<=0||Pic.Height<=0||
        !Chapter.Nodes.IsValidIndex(Pic.Node)||Chapter.Nodes[Pic.Node].ImageIndex!=I) { return false; }
    for (const auto& Region:Pic.Regions)
    {
     if (Region.Area.IsEmpty()||Region.Points.Num()<3) { return false; }
     for (const auto& Point:Region.Points) { if (Point.ContainsNaN()) { return false; } }
    }
   }
  }
  return true;
 }
}

// Source anchors are case-sensitive, while Unreal hashes FString keys without case.
static FString AnchorKey(const FString& Anchor)
{
 FString Key;
 Key.Reserve(Anchor.Len()*4);
 for (const TCHAR Ch:Anchor) { Key+=FString::Printf(TEXT("%04x"),static_cast<uint32>(Ch)); }
 return Key;
}

static FString DocumentKey(const FString& Scope,FGameplayTag Kind,const FString& Code)
{
 return FString::Printf(TEXT("%d:%s:%s:%s"),Scope.Len(),*Scope,*Kind.ToString(),*Code.ToLower());
}

bool FDnd5eVolumeCatalog::ReplaceRecords(const TArray<FDnd5eVolumeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 TMap<FString,int32> Docs;
 TMap<FDnd5eRecordId,TMap<FString,FDnd5eVolumeLocation>> Areas;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Volume.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Volume record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Volume::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate volume identity.")); }
  if (!Dnd5e::Volume::ValidChapters(R)) { return Fail(TEXT("Invalid chapter, anchor or media structure.")); }
  const FString Key=DocumentKey(Id.DatasetNamespace,Id.Category,R.DocumentId);
  if (Docs.Contains(Key)) { return Fail(TEXT("Duplicate document code in this namespace and kind.")); }
  Docs.Add(Key,I);
  for (int32 C=0;C<R.Chapters.Num();++C)
  {
   const auto& Chapter=R.Chapters[C];
   for (int32 J=0;J<Chapter.Nodes.Num();++J)
   {
    const auto& Node=Chapter.Nodes[J];
    if (Node.Anchor.IsEmpty()) { continue; }
    auto& ById=Areas.FindOrAdd(Id);
    const FString AreaKey=AnchorKey(Node.Anchor);
    if (ById.Contains(AreaKey)) { return Fail(TEXT("Duplicate volume anchor.")); }
    auto& Location=ById.Add(AreaKey);
    Location.RecordId=Id;
    Location.ChapterIndex=C;
    Location.NodeIndex=J;
    Location.ImageIndex=Node.ImageIndex;
   }
  }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);Documents=MoveTemp(Docs);Anchors=MoveTemp(Areas);return true;
}

bool FDnd5eVolumeCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVolumeRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eVolumeCatalog::QueryIds(const FString& Namespace) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if (Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eVolumeCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (!Dnd5e::Volume::IsCategory(S.Category)) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::Volume::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eVolumeCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eVolumeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 const auto Category=Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category;
 if ((Ref.bHasTargetRecordId||Ref.bHasTargetSelector)&&!Dnd5e::Volume::IsCategory(Category))
 {
  Out={};
  Candidates.Reset();
  return EDnd5eOptionMatchStatus::UnsupportedCategory;
 }
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Category,Dnd5e::Volume::TryMakeId,*this);
}

bool FDnd5eVolumeCatalog::TryGetChapter(const FDnd5eRecordId& Id,int32 ChapterIndex,FDnd5eVolumeChapter& Out) const
{
 Out={};
 const auto* R=FindRecord(Id);
 if (!R||!R->Chapters.IsValidIndex(ChapterIndex)) { return false; }
 Out=R->Chapters[ChapterIndex];
 return true;
}

bool FDnd5eVolumeCatalog::FindDocument(const FString& Namespace,FGameplayTag Kind,const FString& DocumentId,FDnd5eRecordId& Out) const
{
 Out={};
 if (!Dnd5e::Volume::IsCategory(Kind)||Namespace.IsEmpty()||DocumentId.IsEmpty()) { return false; }
 const auto* I=Documents.Find(DocumentKey(Namespace,Kind,DocumentId));
 if (!I) { return false; }
 Out=Records[*I].Header.RecordId;
 return true;
}

bool FDnd5eVolumeCatalog::FindArea(const FDnd5eRecordId& Id,const FString& Anchor,FDnd5eVolumeLocation& Out) const
{
 const auto* Areas=Anchors.Find(Id);
 const auto* Destination=Areas?Areas->Find(AnchorKey(Anchor)):nullptr;
 Out={};
 if (Destination) { Out=*Destination;return true; }
 const auto* R=FindRecord(Id);
 if (!R||Anchor.IsEmpty()) { return false; }
 // A few map regions capitalize the target differently from the chapter's anchor.
 // Keep exact matches authoritative, and accept a folded match only when it is unique.
 for (int32 C=0;C<R->Chapters.Num();++C)
 {
  for (int32 N=0;N<R->Chapters[C].Nodes.Num();++N)
  {
   const auto& Node=R->Chapters[C].Nodes[N];
   if (!Node.Anchor.Equals(Anchor,ESearchCase::IgnoreCase)) { continue; }
   if (Out.NodeIndex!=INDEX_NONE) { Out={};return false; }
   Out.RecordId=Id;
   Out.ChapterIndex=C;
   Out.NodeIndex=N;
   Out.ImageIndex=Node.ImageIndex;
  }
 }
 return Out.NodeIndex!=INDEX_NONE;
}

bool FDnd5eVolumeCatalog::FollowLink(const FDnd5eRecordId& From,const FDnd5eVolumeLink& Link,FDnd5eVolumeLocation& Out) const
{
 Out={};
 if (!FindRecord(From)) { return false; }
 if (!Link.Area.IsEmpty()) { return FindArea(From,Link.Area,Out); }
 FDnd5eRecordId Target;
 if (!FindDocument(From.DatasetNamespace,Link.DocumentKind,Link.DocumentId,Target)) { return false; }
 const auto* R=FindRecord(Target);
 const int32 Index=Link.ChapterIndex==-1?0:Link.ChapterIndex;
 if (!R||!R->Chapters.IsValidIndex(Index)||Link.SectionIndex < -1) { return false; }
 int32 Node=0;
 if (!Link.SectionName.IsEmpty())
 {
  Node=Dnd5e::Volume::FindHeading(R->Chapters[Index],Link.SectionName,Link.SectionIndex);
  if (Node==INDEX_NONE) { return false; }
 }
 Out.RecordId=Target;
 Out.ChapterIndex=Index;
 Out.NodeIndex=Node;
 Out.ImageIndex=R->Chapters[Index].Nodes[Node].ImageIndex;
 return true;
}


bool FDnd5eVolumeCatalog::FindIndexHeading(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 HeadingIndex,FDnd5eVolumeLocation& Out) const
{
 Out={};
 const auto* Record=FindRecord(Id);
 if (!Record||!Record->Chapters.IsValidIndex(ChapterIndex)) { return false; }
 const auto& Chapter=Record->Chapters[ChapterIndex];
 if (!Chapter.Headings.IsValidIndex(HeadingIndex)) { return false; }
 const auto& Heading=Chapter.Headings[HeadingIndex];
 const auto SetLocation=[&Out](const FDnd5eRecordId& Target,int32 ChapterNumber,const FDnd5eVolumeChapter& Content,int32 Node)
 {
  Out.RecordId=Target;
  Out.ChapterIndex=ChapterNumber;
  Out.NodeIndex=Node;
  Out.ImageIndex=Content.Nodes[Node].ImageIndex;
 };
 if (Chapter.Nodes.IsValidIndex(Heading.Node))
 {
  SetLocation(Id,ChapterIndex,Chapter,Heading.Node);
  return true;
 }

 // A chapter containing only a publication note can delegate its headings to the linked chapter.
 if (Chapter.Nodes.Num()==2&&Chapter.Nodes[1].Kind==TEXT("text")&&
     Chapter.Nodes[1].Text.TrimStartAndEnd().StartsWith(TEXT("{@note "),ESearchCase::CaseSensitive)&&
     Chapter.Links.Num()==1&&Chapter.Links[0].Node==1&&Chapter.Links[0].DocumentKind.IsValid())
 {
  FDnd5eVolumeLocation Redirect;
  if (FollowLink(Id,Chapter.Links[0],Redirect)&&
      (Redirect.RecordId!=Id||Redirect.ChapterIndex!=ChapterIndex))
  {
   const auto& Target=FindRecord(Redirect.RecordId)->Chapters[Redirect.ChapterIndex];
   int32 Node=Dnd5e::Volume::FindHeading(Target,Heading.Text,Heading.Index);
   if (Node==INDEX_NONE) { Node=Dnd5e::Volume::FindHeadingFallback(Target,Heading); }
   if (Target.Nodes.IsValidIndex(Node))
   {
    SetLocation(Redirect.RecordId,Redirect.ChapterIndex,Target,Node);
    return true;
   }
  }
 }

 // Some older indexes list separately supplied chapters as headings of the first chapter.
 if (Heading.Index>0||Heading.Depth!=0||Heading.bStatblock) { return false; }
 int32 Found=INDEX_NONE;
 for (int32 I=0;I<Record->Chapters.Num();++I)
 {
  if (I==ChapterIndex) { continue; }
  const auto& Candidate=Record->Chapters[I];
  if (!Candidate.Title.Equals(Heading.Text.TrimStartAndEnd(),ESearchCase::IgnoreCase)&&
      !Candidate.Nodes[0].Title.Equals(Heading.Text.TrimStartAndEnd(),ESearchCase::IgnoreCase)) { continue; }
  if (Found!=INDEX_NONE) { return false; }
  Found=I;
 }
 if (Found==INDEX_NONE) { return false; }
 SetLocation(Id,Found,Record->Chapters[Found],0);
 return true;
}

bool FDnd5eVolumeCatalog::FindMapParent(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 ImageIndex,FDnd5eVolumeLocation& Out) const
{
 Out={};
 const auto* R=FindRecord(Id);
 if (!R||!R->Chapters.IsValidIndex(ChapterIndex)||!R->Chapters[ChapterIndex].Images.IsValidIndex(ImageIndex)) { return false; }
 const auto& Image=R->Chapters[ChapterIndex].Images[ImageIndex];
 FDnd5eVolumeLocation Target;
 if (!FindArea(Id,Image.ParentId,Target)||Target.ImageIndex<0) { return false; }
 Out=Target;
 return true;
}

TArray<FDnd5eVolumeLocation> FDnd5eVolumeCatalog::SearchChapters(const FDnd5eRecordId& Id,const FString& Text,int32 Limit) const
{
 TArray<FDnd5eVolumeLocation> Matches;
 const auto* R=FindRecord(Id);
 const auto Needle=Text.TrimStartAndEnd();
 if (!R||Needle.IsEmpty()||Limit<1) { return Matches; }
 for (int32 C=0;C<R->Chapters.Num();++C)
 {
  const auto& Chapter=R->Chapters[C];
  for (int32 I=0;I<Chapter.Nodes.Num();++I)
  {
   const auto& Node=Chapter.Nodes[I];
   if (!Node.Title.Contains(Needle)&&!Node.Text.Contains(Needle)&&!(I==0&&Chapter.Title.Contains(Needle))) { continue; }
   auto& Hit=Matches.AddDefaulted_GetRef();
   Hit.RecordId=Id;
   Hit.ChapterIndex=C;
   Hit.NodeIndex=I;
   Hit.ImageIndex=Node.ImageIndex;
   if (Matches.Num()>=FMath::Min(Limit,1000)) { return Matches; }
  }
 }
 return Matches;
}

const FDnd5eVolumeRecord* FDnd5eVolumeCatalog::FindRecord(const FDnd5eRecordId& Id) const
{
 const auto* Index=Indices.Find(Id);
 return Index?&Records[*Index]:nullptr;
}
