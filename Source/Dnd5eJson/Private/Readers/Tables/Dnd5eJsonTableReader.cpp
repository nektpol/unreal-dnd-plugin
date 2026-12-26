// Developed by Neko Creative Technologies
#include "Readers/Tables/Dnd5eJsonTableReader.h"
#include "Catalog/Tables/Dnd5eTableCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Tables
{
 using namespace PublicationFields;

 static bool ReadChapter(const FJsonObject& O,const FString& At,FDnd5eTableChapter& Chapter,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("chapter"));
  if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("chapter"));
  TSharedPtr<FJsonObject> Object;
  FString Literal;
  if (!RequireObject(V,P,Object,S)||!CheckAllowedKeys(*Object,{TEXT("name"),TEXT("index"),TEXT("ordinal")},P,S)||
      !Text(*Object,TEXT("name"),P,Chapter.Name,S)||!ReadRequiredInteger(*Object,TEXT("index"),P,0,MAX_int32,Chapter.Index,Literal,S)) { return false; }
  const auto Ordinal=FindExactField(*Object,TEXT("ordinal"));
  if (!Ordinal) { return true; }
  const FString Key=AppendPointer(P,TEXT("ordinal"));
  TSharedPtr<FJsonObject> Label;
  if (!RequireObject(Ordinal,Key,Label,S)||!CheckAllowedKeys(*Label,{TEXT("type"),TEXT("identifier")},Key,S)||
      !Text(*Label,TEXT("type"),Key,Chapter.OrdinalType,S)) { return false; }
  const auto Identifier=FindExactField(*Label,TEXT("identifier"));
  if (!Identifier) { return true; }
  if (Identifier->Type!=EJson::Number) { return Text(*Label,TEXT("identifier"),Key,Chapter.OrdinalIdentifier,S); }
  int32 Number;
  return ReadRequiredInteger(*Label,TEXT("identifier"),Key,0,MAX_int32,Number,Chapter.OrdinalIdentifier,S);
 }

 static bool ReadMember(const FJsonObject& O,const FString& At,FDnd5eTableMember& M,FReadState& S,bool bChild)
 {
  if (bChild)
  {
   if (!CheckAllowedKeys(O,{TEXT("type"),TEXT("rows"),TEXT("colLabels"),TEXT("colLabelRows"),TEXT("colStyles"),
       TEXT("caption"),TEXT("intro"),TEXT("footnotes"),TEXT("outro"),TEXT("isStriped"),TEXT("isNameGenerator"),
       TEXT("page"),TEXT("path"),TEXT("section"),TEXT("sectionIndex")},At,S)) { return false; }
   if (FindExactField(O,TEXT("section"))&&!Text(O,TEXT("section"),At,M.Section,S)) { return false; }
   FString Literal;
   if (FindExactField(O,TEXT("sectionIndex"))&&!ReadRequiredInteger(O,TEXT("sectionIndex"),At,0,MAX_int32,M.SectionIndex,Literal,S)) { return false; }
   if (const auto Path=FindExactField(O,TEXT("path")))
   {
    if (!Each(Path,AppendPointer(At,TEXT("path")),S,[&](const Value& V,const FString& P)
    {
     TSharedPtr<FJsonObject> Part;
     auto& Entry=M.Path.AddDefaulted_GetRef();
     if (!RequireObject(V,P,Part,S)||!CheckAllowedKeys(*Part,{TEXT("name"),TEXT("page")},P,S)||!Text(*Part,TEXT("name"),P,Entry.Name,S)) { return false; }
     const auto Page=FindExactField(*Part,TEXT("page"));
     return !Page||ReadPage(Page,AppendPointer(P,TEXT("page")),Entry.Page,S);
    })) { return false; }
   }
  }
  const auto Page=FindExactField(O,TEXT("page"));
  if (Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),M.Page,S)) { return false; }
  if (!ReadPublishedTable(O,At,M.Content,S)) { return false; }
  const auto* Table=M.Content.Payload.GetPtr<FDnd5eTableContent>();
  if (!Table||Table->Rows.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("rows")),TEXT("Expected at least one table row.")); }
  return true;
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eTableRecord& R,FReadState& Document)
 {
  // The generated index is a collection of separate publications. Keep both per-record and document limits.
  constexpr int32 IndexLimit=250000;
  if (Document.Budget->ContentValues>=IndexLimit)
  { return Fail(Document,Codes::ResourceLimitExceeded,At,TEXT("Table index Content limit exceeded.")); }
  FReadState S=Document;
  S.Budget=MakeShared<FReadBudget>();
  auto& Origin=R.Header.Provenance[0];
  R.Header.DisplayName=R.Identity.Name;
  R.SourceRecordJson=Origin.AdditionalMetadataJson;
  const bool bGroup=At.StartsWith(TEXT("/tableGroup/"),ESearchCase::CaseSensitive);
  R.Kind=bGroup?EDnd5eTableKind::Group:EDnd5eTableKind::Table;
  if (FindExactField(O,TEXT("type")))
  {
   FString Type;
   if (!Text(O,TEXT("type"),At,Type,S)) { return false; }
   if (Type!=(bGroup?TEXT("tableGroup"):TEXT("table")))
   { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("type")),TEXT("Declaration type disagrees with publication array.")); }
  }
  if (!ReadSourceMemberships(O,At,Origin.Memberships,S)||!ReadSourceCitations(O,TEXT("otherSources"),At,R.OtherSources,S)||
      !ReadChapter(O,At,R.Chapter,S)) { return false; }
  if (const auto Parent=FindExactField(O,TEXT("parentEntity")))
  {
   TSharedPtr<FJsonObject> Entity;
   const FString P=AppendPointer(At,TEXT("parentEntity"));
   if (!RequireObject(Parent,P,Entity,S)||!CheckAllowedKeys(*Entity,{TEXT("prop"),TEXT("uid")},P,S)||
       !Text(*Entity,TEXT("prop"),P,R.ParentType,S)||!Text(*Entity,TEXT("uid"),P,R.ParentUid,S)) { return false; }
  }
  if (const auto Data=FindExactField(O,TEXT("data")))
  {
   TSharedPtr<FJsonObject> Hints;
   const FString P=AppendPointer(At,TEXT("data"));
   if (!RequireObject(Data,P,Hints,S)||!ReadOptionalBool(*Hints,TEXT("tableIgnore"),P,R.bIgnoreForGeneration,S)) { return false; }
  }
  if (const auto Links=FindExactField(O,TEXT("reprintedAs")))
  {
   if (!Each(Links,AppendPointer(At,TEXT("reprintedAs")),S,[&](const Value& V,const FString& P)
   {
    FString Uid,Label;
    if (!GrantValues::Text(V,P,Uid,S)) { return false; }
    TArray<FString> Parts;
    Uid.ParseIntoArray(Parts,TEXT("|"),false);
    auto& Link=R.Reprints.AddDefaulted_GetRef();
    FDnd5eRecordId Target;
    if (Parts.Num()!=2||!TryReadRecordSelector(TEXT("table"),Parts,Link,Label)||
        !Dnd5e::Tables::TryMakeId(R.Header.RecordId.DatasetNamespace,Link,Target)||Target==R.Header.RecordId)
    { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a distinct table name and publication.")); }
    return true;
   })) { return false; }
  }
  if (bGroup)
  {
   if (!Each(FindExactField(O,TEXT("tables")),AppendPointer(At,TEXT("tables")),S,[&](const Value& V,const FString& P)
   {
    TSharedPtr<FJsonObject> Member;
    FString Type;
    if (!RequireObject(V,P,Member,S)||!Text(*Member,TEXT("type"),P,Type,S)) { return false; }
    if (Type!=TEXT("table")) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a table in the group.")); }
    return ReadMember(*Member,P,R.Tables.AddDefaulted_GetRef(),S,true);
   })) { return false; }
  }
  else if (!ReadMember(O,At,R.Tables.AddDefaulted_GetRef(),S,false)) { return false; }

  Document.Budget->ContentValues+=S.Budget->ContentValues;
  if (Document.Budget->ContentValues>IndexLimit)
  { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Table index Content limit exceeded.")); }

  static const TSet<FString> Common={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("type"),TEXT("chapter"),TEXT("parentEntity"),
   TEXT("data"),TEXT("reprintedAs"),TEXT("otherSources"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  static const TSet<FString> Body={TEXT("rows"),TEXT("colStyles"),TEXT("colLabels"),TEXT("colLabelRows"),TEXT("caption"),
   TEXT("intro"),TEXT("footnotes"),TEXT("outro"),TEXT("isStriped"),TEXT("isNameGenerator")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Common.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Body.Contains(Key)||Key==TEXT("tables"))
   {
    if (bGroup!=(Key==TEXT("tables"))) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Mixed table and table group fields.")); }
    continue;
   }
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported primary table inheritance.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Tables.PreservedDeclaration"),P,TEXT("Unknown table declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonTableReadResult FDnd5eJsonTableReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonTableReadResult Result;
 Result.Status=EDnd5eJsonReadStatus::Failure;
 TMap<FDnd5eRecordId,Publications::FSupplement> Unused;
 TArray<FDnd5eTableRecord> Records;
 if (!Publications::ReadRows(Documents,{{TEXT("table"),nullptr,Dnd5e::Category::Table},{TEXT("tableGroup"),nullptr,Dnd5e::Category::Table}},
     TEXT("Dnd5e.Tables.InvalidInput"),Dnd5e::Tables::TryMakeId,Dnd5eJsonReader::Tables::ReadPrimary,Records,Unused,Result.Diagnostics)) { return Result; }
 FDnd5eTableCatalog Validation;
 TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);
 Result.Status=EDnd5eJsonReadStatus::Success;
 return Result;
}
