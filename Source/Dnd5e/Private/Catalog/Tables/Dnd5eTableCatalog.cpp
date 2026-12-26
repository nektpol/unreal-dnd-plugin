// Developed by Neko Creative Technologies
#include "Catalog/Tables/Dnd5eTableCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Tables
{
 bool ValidConfiguration(const FDnd5eTableRecord& R)
 {
  if ((R.Kind!=EDnd5eTableKind::Table&&R.Kind!=EDnd5eTableKind::Group)||R.Tables.IsEmpty()||
      (R.Kind==EDnd5eTableKind::Table&&R.Tables.Num()!=1)||R.Chapter.Index < -1||
      (R.Chapter.Index==-1)!=R.Chapter.Name.IsEmpty()||R.ParentType.IsEmpty()!=R.ParentUid.IsEmpty()) { return false; }
  for (const auto& Member:R.Tables)
  {
   if (Member.Content.Kind!=Dnd5e::Content::Block::Table||Member.SectionIndex < -1||
       !UDnd5eContentValidationLibrary::ValidateContent(R.Header.RecordId,{Member.Content}).bValid) { return false; }
  }
  for (const auto& Target:R.Reprints)
  {
   FDnd5eRecordId Id;
   if (!TryMakeId(R.Header.RecordId.DatasetNamespace,Target,Id)||Id==R.Header.RecordId) { return false; }
  }
  return true;
 }
}

bool FDnd5eTableCatalog::ReplaceRecords(const TArray<FDnd5eTableRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Tables.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Table record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Tables::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate table identity.")); }
  if (!Dnd5e::Tables::ValidConfiguration(R)) { return Fail(TEXT("Invalid table members, origin or reprints.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eTableCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eTableRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eTableCatalog::QueryIds(const FString& Namespace,EDnd5eTableKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eTableKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eTableCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,Dnd5e::Category::Table,Dnd5e::Tables::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eTableCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eTableRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Table,Dnd5e::Tables::TryMakeId,*this);
}
