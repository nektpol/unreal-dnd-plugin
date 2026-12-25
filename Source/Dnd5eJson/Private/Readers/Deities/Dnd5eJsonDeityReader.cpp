// Developed by Neko Creative Technologies
#include "Readers/Deities/Dnd5eJsonDeityReader.h"
#include "Readers/Dnd5eJsonAlignment.h"
#include "Readers/Dnd5eJsonPublicationFields.h"
#include "Catalog/Deities/Dnd5eDeityCatalog.h"
#include "Deities/Dnd5eDeityLibrary.h"

namespace Dnd5eJsonReader::Deities
{
 using namespace PublicationFields;
 using Record=FDnd5eDeityRecord;
 using Dnd5e::Deities::TryMakeId;

 static bool Identity(const FJsonObject& O,const FString& At,FDnd5eRecordSelector& Selector,FDnd5eRecordId& Id,FReadState& S)
 {
  FString Name,Pantheon,Source;
  if (!Text(O,TEXT("name"),At,Name,S)||!Text(O,TEXT("pantheon"),At,Pantheon,S)||!Text(O,TEXT("source"),At,Source,S)) { return false; }
  Selector=UDnd5eDeityLibrary::MakeDeitySelector(Name,Pantheon,Source);
  return TryMakeId(S.Context.DatasetNamespace,Selector,Id)||Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid deity identity."));
 }

 static bool ReadLinks(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  FDnd5eRecordId Id;
  if (const auto Copy=FindExactField(O,TEXT("_copy")))
  {
   const FString P=AppendPointer(At,TEXT("_copy"));TSharedPtr<FJsonObject> Parent;
   if (!RequireObject(Copy,P,Parent,S)||!CheckAllowedKeys(*Parent,{TEXT("name"),TEXT("pantheon"),TEXT("source")},P,S)||
       !Identity(*Parent,P,R.CopySource,Id,S)) { return false; }
  }
  if (const auto Extension=FindExactField(O,TEXT("customExtensionOf")))
  {
   const FString P=AppendPointer(At,TEXT("customExtensionOf"));FString Uid,Display;TArray<FString> Parts;
   if (!GrantValues::Text(Extension,P,Uid,S)) { return false; }
   Uid.ParseIntoArray(Parts,TEXT("|"),false);
   if (Parts.Num()!=3||!TryReadRecordSelector(TEXT("deity"),Parts,R.ExtensionOf,Display)||!TryMakeId(S.Context.DatasetNamespace,R.ExtensionOf,Id))
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected deity name, pantheon and source.")); }
  }
  return true;
 }

 static bool ReadRow(const Value& Row,const FString& At,Record& R,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;S.SourceId.Reset();
  if (!RequireObject(Row,At,O,S)||!Identity(*O,At,R.Identity,R.Header.RecordId,S)) { return false; }
  S.SourceId=R.Identity.SourceId;R.Header.DisplayName=R.Identity.Name;
  auto& Origin=R.Header.Provenance.AddDefaulted_GetRef();Origin.SourceId=S.SourceId;
  Origin.RelativeFilePath=S.Context.RelativeFilePath;Origin.JsonPointer=At;
  if (!SerializeValue(Row,R.SourceRecordJson,At,S)||!ReadSourceMemberships(*O,At,Origin.Memberships,S)||
      !ReadSourceCitations(*O,TEXT("additionalSources"),At,R.AdditionalSources,S)||!ReadLinks(*O,At,R,S)) { return false; }
  Origin.AdditionalMetadataJson=R.SourceRecordJson;
  if (const auto Page=FindExactField(*O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),Origin.Page,S)) { return false; }
  const auto Optional=[&](const TCHAR* Key,FString& Out){return !FindExactField(*O,Key)||Text(*O,Key,At,Out,S);};
  if (!Optional(TEXT("title"),R.Title)||!Optional(TEXT("category"),R.Category)||!Optional(TEXT("province"),R.Province)||
      !Optional(TEXT("plane"),R.Plane)||!Optional(TEXT("worshipers"),R.Worshipers)||!Optional(TEXT("reprintAlias"),R.ReprintAlias)||
      !Strings(*O,TEXT("domains"),At,R.Domains,S)||!Strings(*O,TEXT("altNames"),At,R.Header.Aliases,S)) { return false; }
  if (const auto Alignment=FindExactField(*O,TEXT("alignment")))
  {
   const FString P=AppendPointer(At,TEXT("alignment"));const TArray<Value>* Values=nullptr;TArray<FString> Parts;
   if (!RequireArray(Alignment,P,Values,S)||!ReadAlignmentCodes(*Values,P,Parts,S)) { return false; }
   AddSimpleAlignmentTags(Parts,R.Alignment);
   if (R.Alignment.IsEmpty()||R.Alignment.Num()!=Parts.Num()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a single deity alignment.")); }
  }
  if (FindExactField(*O,TEXT("piety")))
  {
   bool bPiety=false;if (!ReadOptionalBool(*O,TEXT("piety"),At,bPiety,S)) { return false; }
   R.Piety=bPiety?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
  }
  if (FindExactField(*O,TEXT("symbol")))
  {
   FString Label;
   if (!Text(*O,TEXT("symbol"),At,Label,S)||!ReadInlines(Label,AppendPointer(At,TEXT("symbol")),R.Symbol,S)) { return false; }
  }
  if (const auto Image=FindExactField(*O,TEXT("symbolImg")))
  {
   const FString P=AppendPointer(At,TEXT("symbolImg"));
   if (!ReadContent(Image,P,R.SymbolImage,S)) { return false; }
   if (R.SymbolImage.Kind!=Dnd5e::Content::Block::Image) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a supported symbol image.")); }
  }
  if (const auto Entries=FindExactField(*O,TEXT("entries")))
  {
   const FString P=AppendPointer(At,TEXT("entries"));
   if (!ReadBlocks(Entries,P,R.Description,S)) { return false; }
   if (R.Description.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected deity entries.")); }
  }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("pantheon"),TEXT("title"),TEXT("category"),TEXT("province"),
   TEXT("plane"),TEXT("worshipers"),TEXT("reprintAlias"),TEXT("altNames"),TEXT("domains"),TEXT("alignment"),TEXT("symbol"),TEXT("symbolImg"),
   TEXT("piety"),TEXT("entries"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("additionalSources"),TEXT("_copy"),TEXT("customExtensionOf")};
  for (const auto& Key:GrantValues::Keys(*O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported deity generation.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(*O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Deities.PreservedDeclaration"),P,TEXT("Unknown deity field retained."));
  }
  return true;
 }

 static void Inherit(Record& R,const Record& Parent)
 {
  // Identity, publication evidence and the two source links describe the child itself.
  R.Header.Provenance.Append(Parent.Header.Provenance);
  if (R.Header.Aliases.IsEmpty()) { R.Header.Aliases=Parent.Header.Aliases; }
  if (R.Alignment.IsEmpty()) { R.Alignment=Parent.Alignment; }
  if (R.Domains.IsEmpty()) { R.Domains=Parent.Domains; }
  if (R.Title.IsEmpty()) { R.Title=Parent.Title; }
  if (R.Category.IsEmpty()) { R.Category=Parent.Category; }
  if (R.Province.IsEmpty()) { R.Province=Parent.Province; }
  if (R.Plane.IsEmpty()) { R.Plane=Parent.Plane; }
  if (R.Worshipers.IsEmpty()) { R.Worshipers=Parent.Worshipers; }
  if (R.Symbol.IsEmpty()) { R.Symbol=Parent.Symbol; }
  if (!R.SymbolImage.Kind.IsValid()) { R.SymbolImage=Parent.SymbolImage; }
  if (R.Piety==EDnd5eDataAvailability::Unknown) { R.Piety=Parent.Piety; }
  if (R.Description.IsEmpty()) { R.Description=Parent.Description; }
 }

 static bool Assemble(TArray<Record>& Records,const TMap<FDnd5eRecordId,int32>& Ids,TArray<FDnd5eDiagnostic>& Issues)
 {
  TSet<int32> Finished;int64 Expanded=0;
  const auto Reject=[&](int32 Index,const TCHAR* Message)
  {
   const auto& O=Records[Index].Header.Provenance[0];
   auto& D=Issues.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Deities.InvalidCopy");D.Message=Message;D.Severity=EDnd5eDiagnosticSeverity::Error;
   D.JsonPointer=AppendPointer(O.JsonPointer,TEXT("_copy"));D.RelativeFilePath=O.RelativeFilePath;return false;
  };
  for (int32 I=0;I<Records.Num();++I)
  {
   TArray<int32> Chain;int32 Current=I;
   while (Records[Current].CopySource.Category.IsValid()&&!Finished.Contains(Current))
   {
    if (Chain.Contains(Current)||Chain.Num()>=32) { return Reject(Current,TEXT("Cyclic or excessively deep deity copy.")); }
    FDnd5eRecordId Id;TryMakeId(Records[Current].Header.RecordId.DatasetNamespace,Records[Current].CopySource,Id);
    const int32* Parent=Ids.Find(Id);
    if (!Parent) { return Reject(Current,TEXT("Deity copy source was not supplied.")); }
    Chain.Add(Current);Current=*Parent;
   }
   while (!Chain.IsEmpty())
   {
    const int32 Child=Chain.Pop();const auto& Parent=Records[Current];
    if (Parent.Header.Provenance.Num()>32) { return Reject(Child,TEXT("Deity copy chain limit exceeded.")); }
    for (const auto& O:Parent.Header.Provenance) { Expanded+=O.AdditionalMetadataJson.Len(); }
    if (Expanded>67108864) { return Reject(Child,TEXT("Deity copy expansion limit exceeded.")); }
    Inherit(Records[Child],Parent);Finished.Add(Child);Current=Child;
   }
  }
  return true;
 }
}

FDnd5eJsonDeityReadResult FDnd5eJsonDeityReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::Deities;
 FDnd5eJsonDeityReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty()||Documents.Num()>1024)
 {
  auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Deities.InvalidInput");D.Severity=EDnd5eDiagnosticSeverity::Error;
  D.Message=TEXT("Supply 1 to 1024 documents.");return Result;
 }
 TArray<Record> Records;TMap<FDnd5eRecordId,int32> Ids;int64 Total=0;
 for (const auto& Document:Documents)
 {
  FReadState S{Document.Context,Document.JsonText,Result.Diagnostics,FString{}};
  Total+=Document.JsonText.Len();
  if (Total>67108864) { Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Deity input budget exceeded."));return Result; }
  Value Root;TSharedPtr<FJsonObject> O;const TArray<Value>* Rows=nullptr;
  if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),O,S)||
      !CheckAllowedKeys(*O,{TEXT("_meta"),TEXT("deity")},TEXT(""),S)||!ReadRequiredArray(*O,TEXT("deity"),TEXT(""),Rows,S)) { return Result; }
  if (Rows->Num()>100000-Records.Num()) { Fail(S,Codes::ResourceLimitExceeded,TEXT("/deity"),TEXT("Deity row limit exceeded."));return Result; }
  for (int32 I=0;I<Rows->Num();++I)
  {
   const FString P=AppendPointer(TEXT("/deity"),FString::FromInt(I));const int32 Index=Records.AddDefaulted();
   auto& R=Records[Index];
   if (!ReadRow((*Rows)[I],P,R,S)) { return Result; }
   if (Ids.Contains(R.Header.RecordId)) { Fail(S,Codes::InvalidFieldValue,P,TEXT("Duplicate deity."));return Result; }
   Ids.Add(R.Header.RecordId,Index);
  }
 }
 if (!Assemble(Records,Ids,Result.Diagnostics)) { return Result; }
 FDnd5eDeityCatalog Validation;TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);Result.Status=EDnd5eJsonReadStatus::Success;return Result;
}
