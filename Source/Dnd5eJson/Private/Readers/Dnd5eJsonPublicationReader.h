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
  FDnd5eRecordProvenance Origin;
 };

 inline bool ReadSupplement(const FJsonObject& O,const FString& At,FDnd5eSupplementaryContent& Content,FReadState& S)
 {
  if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("entries"),TEXT("images")},At,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("entries"));V&&!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Content.Entries,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("images"));V&&!ReadSupplementaryImages(V,AppendPointer(At,TEXT("images")),Content.Images,S)) { return false; }
  return true;
 }

 template<typename RecordType,typename ResultType,typename CatalogType>
 ResultType Read(const TArray<FDnd5eJsonDocument>& Documents,const TCHAR* PrimaryField,const TCHAR* SupplementField,
  FGameplayTag Category,FName InvalidInputCode,bool (*MakeId)(const FString&,const FDnd5eRecordSelector&,FDnd5eRecordId&),
  bool (*ReadPrimary)(const FJsonObject&,const FString&,RecordType&,FReadState&))
 {
  ResultType Result;Result.Status=EDnd5eJsonReadStatus::Failure;
  if (Documents.IsEmpty()||Documents.Num()>1024)
  {
   auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;
   D.Code=InvalidInputCode;D.Message=TEXT("Supply 1 to 1024 documents.");return Result;
  }
  TArray<RecordType> Records;
  TMap<FDnd5eRecordId,FSupplement> Supplements;
  int64 Total=0;
  for (const auto& Document:Documents)
  {
   FReadState S{Document.Context,Document.JsonText,Result.Diagnostics,FString{}};
   Total+=Document.JsonText.Len();
   if (Total>67108864) { Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Publication document aggregate limit exceeded."));return Result; }
   TSharedPtr<FJsonValue> Root;TSharedPtr<FJsonObject> Object;
   if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),Object,S)||
       !CheckAllowedKeys(*Object,{TEXT("_meta"),PrimaryField,SupplementField},TEXT(""),S)) { return Result; }
   bool bRecognized=false;
   for (const TCHAR* Field:{PrimaryField,SupplementField})
   {
    const auto V=FindExactField(*Object,Field);
    if (!V) { continue; }
    bRecognized=true;
    const FString Path=AppendPointer(TEXT(""),Field);
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if (!RequireArray(V,Path,Rows,S)) { return Result; }
    if (Rows->Num()>100000-Records.Num()-Supplements.Num()) { Fail(S,Codes::ResourceLimitExceeded,Path,TEXT("Publication row limit exceeded."));return Result; }
    for (int32 I=0;I<Rows->Num();++I)
    {
     const auto& Row=(*Rows)[I];TSharedPtr<FJsonObject> O;
     const auto At=AppendPointer(Path,FString::FromInt(I));
     FDnd5eRecordSelector Identity;Identity.Category=Category;Identity.bHasSource=true;
     FDnd5eRecordId Id;S.SourceId.Reset();
     if (!RequireObject(Row,At,O,S)||!ReadRequiredString(*O,TEXT("name"),At,Identity.Name,S)||!ReadRequiredString(*O,TEXT("source"),At,Identity.SourceId,S)) { return Result; }
     if (!MakeId(Document.Context.DatasetNamespace,Identity,Id))
     { Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid record identity."));return Result; }
     S.SourceId=Identity.SourceId;
     FDnd5eRecordProvenance Origin;Origin.SourceId=S.SourceId;Origin.RelativeFilePath=Document.Context.RelativeFilePath;Origin.JsonPointer=At;
     if (!SerializeValue(Row,Origin.AdditionalMetadataJson,At,S)) { return Result; }
     if (const auto Page=FindExactField(*O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),Origin.Page,S)) { return Result; }
     if (FCString::Strcmp(Field,SupplementField)==0)
     {
      if (Supplements.Contains(Id)) { Fail(S,Codes::InvalidFieldValue,At,TEXT("Duplicate supplementary record."));return Result; }
      auto& Extra=Supplements.Add(Id);Extra.Origin=MoveTemp(Origin);
      if (!ReadSupplement(*O,At,Extra.Content,S)) { return Result; }
     }
     else
     {
      auto& R=Records.AddDefaulted_GetRef();R.Identity=Identity;R.Header.RecordId=Id;R.Header.Provenance.Add(MoveTemp(Origin));
      if (!ReadPrimary(*O,At,R,S)) { return Result; }
     }
    }
   }
   if (!bRecognized) { Fail(S,Codes::MissingRequiredField,TEXT(""),TEXT("No primary or supplementary arrays were selected."));return Result; }
  }
  int32 Attached=0;
  for (auto& Record:Records)
  {
   if (auto* Extra=Supplements.Find(Record.Header.RecordId))
   {
    Record.SupplementaryContent=MoveTemp(Extra->Content);
    Record.Header.Provenance.Add(MoveTemp(Extra->Origin));Record.bHasSupplementaryContent=true;++Attached;
   }
  }
  CatalogType Validation;TArray<FDnd5eDiagnostic> Issues;
  if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
  Result.Records=MoveTemp(Records);Result.SupplementsAttached=Attached;Result.UnmatchedSupplements=Supplements.Num()-Attached;
  Result.Status=EDnd5eJsonReadStatus::Success;return Result;
 }
}
