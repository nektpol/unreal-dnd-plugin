// Developed by Neko Creative Technologies
#pragma once
#include "Records/Dnd5eIdentityInternal.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"

// Shared by simple name-and-publication domains. A missing source only enumerates candidates.
namespace Dnd5e::PublicationLookup
{
 inline bool Same(const FString& A,const FString& B)
 { return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(),ESearchCase::IgnoreCase); }

 inline bool ValidLink(const FDnd5eRecordSelector& S)
 {
  return !S.Qualifier.IsValid()&&!S.Name.TrimStartAndEnd().IsEmpty()&&
   (S.bHasSource?!S.SourceId.TrimStartAndEnd().IsEmpty():S.SourceId.IsEmpty());
 }

 inline bool MakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out,FGameplayTag Category,const TCHAR* Prefix)
 {
  using namespace Dnd5e::IdentityInternal;
  Out={};
  FString Scope,Name,Source;
  if (Selector.Category!=Category||Selector.Qualifier.IsValid()||!Selector.bHasSource||
      !NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(Selector.Name,true,Name)||!NormalizeIdPart(Selector.SourceId,true,Source)) { return false; }
  Out.DatasetNamespace=Scope;Out.Category=Selector.Category;
  Out.SourceKey=FString(Prefix)+EscapeIdPart(Name)+TEXT("|")+EscapeIdPart(Source);
  return true;
 }

 using FMakeId = bool (*)(const FString&,const FDnd5eRecordSelector&,FDnd5eRecordId&);

 template<typename Record>
 EDnd5eOptionMatchStatus Match(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates,
  FGameplayTag Category,FMakeId TryMakeId,const TArray<Record>& Records,const TMap<FDnd5eRecordId,int32>& Indices)
 {
  using Status=EDnd5eOptionMatchStatus;
  Candidates.Reset();
  if (S.Category!=Category) { return Status::UnsupportedCategory; }
  if (Namespace.TrimStartAndEnd().IsEmpty()||!ValidLink(S)) { return Status::InvalidInput; }
  if (S.bHasSource)
  {
   FDnd5eRecordId Id;
   if (!TryMakeId(Namespace,S,Id)) { return Status::InvalidInput; }
   if (!Indices.Contains(Id)) { return Status::NoMatch; }
   Candidates.Add(Id);return Status::Matched;
  }
  for (const auto& R:Records)
  {
   if (R.Identity.Category==Category&&R.Header.RecordId.DatasetNamespace==Namespace&&Same(S.Name,R.Identity.Name)) { Candidates.Add(R.Header.RecordId); }
  }
  return Status::MissingSource;
 }

 template<typename CatalogType,typename Record>
 EDnd5eOptionMatchStatus Resolve(const FString& Namespace,const FDnd5eReferenceContent& Ref,Record& Out,TArray<FDnd5eRecordId>& Candidates,
  FGameplayTag Category,FMakeId TryMakeId,const CatalogType& Catalog)
 {
  using Status=EDnd5eOptionMatchStatus;
  Out={};Candidates.Reset();
  if (Ref.bHasTargetRecordId)
  {
   const auto& Id=Ref.TargetRecordId;FDnd5eRecordId Expected;
   if (Id.Category!=Category) { return Status::UnsupportedCategory; }
   if (Id.DatasetNamespace!=Namespace||Id.SourceKey.IsEmpty()||
       (Ref.bHasTargetSelector&&(!TryMakeId(Namespace,Ref.TargetSelector,Expected)||Expected!=Id))) { return Status::InvalidInput; }
   if (!Catalog.TryGetRecord(Id,Out)) { return Status::NoMatch; }
   Candidates.Add(Id);return Status::Matched;
  }
  if (!Ref.bHasTargetSelector) { return Status::InvalidInput; }
  const auto Result=Catalog.MatchSelector(Namespace,Ref.TargetSelector,Candidates);
  if (Result==Status::Matched) { Catalog.TryGetRecord(Candidates[0],Out); }
  return Result;
 }
}
