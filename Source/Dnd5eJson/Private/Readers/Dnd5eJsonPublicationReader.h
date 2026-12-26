// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Content/Dnd5eSupplementaryContent.h"

// Joins primary records and their optional supplements by domain, namespace, name and publication.
namespace Dnd5eJsonReader::Publications
{
 struct FSupplement
 {
  FDnd5eSupplementaryContent Content;
  FDnd5eRecordId CopyFrom;
  FDnd5eRecordProvenance Origin;
 };

 inline bool ReadSupplement(const FJsonObject& O,const FString& At,FDnd5eSupplementaryContent& Content,FReadState& S)
 {
  if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("entries"),TEXT("images")},At,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("entries"));V&&!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Content.Entries,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("images"));V&&!ReadSupplementaryImages(V,AppendPointer(At,TEXT("images")),Content.Images,S)) { return false; }
  return true;
 }

 struct FDomain
 {
  const TCHAR* Primary;
  const TCHAR* Supplement;
  FGameplayTag Category;
  // Some datasets provide one anonymous array of results for the whole publication.
  const TCHAR* CollectionName=nullptr;
  const TCHAR* CollectionSource=nullptr;
 };

 template<typename RecordType>
 bool ReadRows(const TArray<FDnd5eJsonDocument>& Documents,std::initializer_list<FDomain> Domains,
  FName InvalidInputCode,bool (*MakeId)(const FString&,const FDnd5eRecordSelector&,FDnd5eRecordId&),
  bool (*ReadPrimary)(const FJsonObject&,const FString&,RecordType&,FReadState&),TArray<RecordType>& Records,
  TMap<FDnd5eRecordId,FSupplement>& Supplements,TArray<FDnd5eDiagnostic>& Diagnostics,bool bAllowSupplementCopies=false)
 {
  if (Documents.IsEmpty()||Documents.Num()>1024)
  {
   auto& D=Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;
   D.Code=InvalidInputCode;D.Message=TEXT("Supply 1 to 1024 documents.");return false;
  }
  TSet<FString> Allowed={TEXT("_meta")};
  for (const auto& Domain:Domains) { Allowed.Add(Domain.Primary);if (Domain.Supplement) { Allowed.Add(Domain.Supplement); } }
  int64 Total=0;
  for (const auto& Document:Documents)
  {
   FReadState S{Document.Context,Document.JsonText,Diagnostics,FString{}};
   Total+=Document.JsonText.Len();
   if (Total>67108864) { Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Publication document aggregate limit exceeded."));return false; }
   TSharedPtr<FJsonValue> Root;TSharedPtr<FJsonObject> Object;
   if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),Object,S)) { return false; }
   for (const auto& Pair:Object->Values)
   {
    const FString Key(Pair.Key.Len(),*Pair.Key);
    if (!Allowed.Contains(Key)) { Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(TEXT(""),Key),TEXT("Unknown publication array."));return false; }
   }
   bool bRecognized=false;
   for (const auto& Domain:Domains)
   for (const TCHAR* Field:{Domain.Primary,Domain.Supplement})
   {
    if (!Field) { continue; }
    const auto V=FindExactField(*Object,Field);
    if (!V) { continue; }
    bRecognized=true;
    const FString Path=AppendPointer(TEXT(""),Field);
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if (!RequireArray(V,Path,Rows,S)) { return false; }
    if (Rows->Num()>100000-Records.Num()-Supplements.Num()) { Fail(S,Codes::ResourceLimitExceeded,Path,TEXT("Publication row limit exceeded."));return false; }
    const bool bCollection=Domain.CollectionName&&Field==Domain.Primary;
    const int32 Count=bCollection?1:Rows->Num();
    for (int32 I=0;I<Count;++I)
    {
     const auto& Row=bCollection?V:(*Rows)[I];
     TSharedPtr<FJsonObject> O;
     const auto At=bCollection?Path:AppendPointer(Path,FString::FromInt(I));
     FDnd5eRecordSelector Identity;Identity.Category=Domain.Category;Identity.bHasSource=true;
     FDnd5eRecordId Id;S.SourceId.Reset();
     if (bCollection)
     {
      Identity.Name=Domain.CollectionName;
      Identity.SourceId=Domain.CollectionSource?Domain.CollectionSource:TEXT("");
      O=MakeShared<FJsonObject>();
      O->SetField(TEXT("table"),Row);
     }
     else if (!RequireObject(Row,At,O,S)||!ReadRequiredString(*O,TEXT("name"),At,Identity.Name,S)||!ReadRequiredString(*O,TEXT("source"),At,Identity.SourceId,S)) { return false; }
     if (!MakeId(Document.Context.DatasetNamespace,Identity,Id))
     { Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid record identity."));return false; }
     S.SourceId=Identity.SourceId;
     FDnd5eRecordProvenance Origin;Origin.SourceId=S.SourceId;Origin.RelativeFilePath=Document.Context.RelativeFilePath;Origin.JsonPointer=At;
     if (!SerializeValue(Row,Origin.AdditionalMetadataJson,At,S)) { return false; }
     if (const auto Page=FindExactField(*O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),Origin.Page,S)) { return false; }
     if (Field==Domain.Supplement)
     {
      if (Supplements.Contains(Id)) { Fail(S,Codes::InvalidFieldValue,At,TEXT("Duplicate supplementary record."));return false; }
      auto& Extra=Supplements.Add(Id);Extra.Origin=MoveTemp(Origin);
      const auto Copy=FindExactField(*O,TEXT("_copy"));
      if (Copy&&bAllowSupplementCopies)
      {
       const FString P=AppendPointer(At,TEXT("_copy"));
       TSharedPtr<FJsonObject> Source;
       FDnd5eRecordSelector Parent;Parent.Category=Domain.Category;Parent.bHasSource=true;
       if (!CheckAllowedKeys(*O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("_copy")},At,S)||
           !RequireObject(Copy,P,Source,S)||!CheckAllowedKeys(*Source,{TEXT("name"),TEXT("source")},P,S)||
           !ReadRequiredString(*Source,TEXT("name"),P,Parent.Name,S)||!ReadRequiredString(*Source,TEXT("source"),P,Parent.SourceId,S)) { return false; }
       if (!MakeId(Document.Context.DatasetNamespace,Parent,Extra.CopyFrom))
       { Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid supplement copy source."));return false; }
      }
      else if (!ReadSupplement(*O,At,Extra.Content,S)) { return false; }
     }
     else
     {
      auto& R=Records.AddDefaulted_GetRef();R.Identity=Identity;R.Header.RecordId=Id;R.Header.Provenance.Add(MoveTemp(Origin));
      if (!ReadPrimary(*O,At,R,S)) { return false; }
     }
    }
   }
   if (!bRecognized) { Fail(S,Codes::MissingRequiredField,TEXT(""),TEXT("No primary or supplementary arrays were selected."));return false; }
  }
  return true;
 }

 template<typename RecordType,typename ResultType,typename CatalogType>
 ResultType Read(const TArray<FDnd5eJsonDocument>& Documents,std::initializer_list<FDomain> Domains,
  FName InvalidInputCode,bool (*MakeId)(const FString&,const FDnd5eRecordSelector&,FDnd5eRecordId&),
  bool (*ReadPrimary)(const FJsonObject&,const FString&,RecordType&,FReadState&),bool bAllowSupplementCopies=false)
 {
  ResultType Result;Result.Status=EDnd5eJsonReadStatus::Failure;
  TArray<RecordType> Records;
  TMap<FDnd5eRecordId,FSupplement> Supplements;
  if (!ReadRows(Documents,Domains,InvalidInputCode,MakeId,ReadPrimary,Records,Supplements,Result.Diagnostics,bAllowSupplementCopies)) { return Result; }
  // Check all copy chains once the input set is complete, including source-only supplements.
  if (bAllowSupplementCopies)
  {
   for (const auto& Pair:Supplements)
   {
    const FSupplement* Current=&Pair.Value;
    int32 Depth=0;
    while (Current->CopyFrom.Category.IsValid())
    {
     const auto* Parent=Supplements.Find(Current->CopyFrom);
     if (!Parent||++Depth>32)
     {
      auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Code=InvalidInputCode;D.Severity=EDnd5eDiagnosticSeverity::Error;
      D.RelativeFilePath=Current->Origin.RelativeFilePath;D.JsonPointer=AppendPointer(Current->Origin.JsonPointer,TEXT("_copy"));
      D.Message=Parent?TEXT("Cyclic or excessively deep supplement copy."):TEXT("Supplement copy source was not supplied.");
      return Result;
     }
     Current=Parent;
    }
   }
  }
  int32 Attached=0;
  int64 ExpandedLength=0;
  for (auto& Record:Records)
  {
   if (auto* Extra=Supplements.Find(Record.Header.RecordId))
   {
    if (bAllowSupplementCopies)
    {
     // Several primaries can share one source. Bound repeated copies of content and evidence.
     for (;;)
     {
      ExpandedLength+=Extra->Origin.AdditionalMetadataJson.Len();
      if (ExpandedLength>67108864)
      {
       auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Code=Codes::ResourceLimitExceeded;D.Severity=EDnd5eDiagnosticSeverity::Error;
       D.RelativeFilePath=Extra->Origin.RelativeFilePath;D.JsonPointer=Extra->Origin.JsonPointer;
       D.Message=TEXT("Expanded supplement limit exceeded.");return Result;
      }
      Record.Header.Provenance.Add(Extra->Origin);
      if (!Extra->CopyFrom.Category.IsValid()) { break; }
      Extra=&Supplements.FindChecked(Extra->CopyFrom);
     }
     Record.SupplementaryContent=Extra->Content;
    }
    else
    {
     Record.Header.Provenance.Add(MoveTemp(Extra->Origin));
     Record.SupplementaryContent=MoveTemp(Extra->Content);
    }
    Record.bHasSupplementaryContent=true;++Attached;
   }
  }
  CatalogType Validation;TArray<FDnd5eDiagnostic> Issues;
  if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
  Result.Records=MoveTemp(Records);Result.SupplementsAttached=Attached;Result.UnmatchedSupplements=Supplements.Num()-Attached;
  Result.Status=EDnd5eJsonReadStatus::Success;return Result;
 }
}
