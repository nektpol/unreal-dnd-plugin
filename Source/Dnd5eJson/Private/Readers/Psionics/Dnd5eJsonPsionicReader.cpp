// Developed by Neko Creative Technologies
#include "Readers/Psionics/Dnd5eJsonPsionicReader.h"
#include "Catalog/Psionics/Dnd5ePsionicCatalog.h"
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5eJsonReader::Psionics
{
 bool Description(const FJsonObject& O,const FString& At,TArray<FDnd5eContentBlock>& Out,FReadState& S)
 {
  TSharedPtr<FJsonValue> Entries;
  if (!ReadRequiredValue(O,TEXT("entries"),EJson::Array,At,Entries,S)) { return false; }
  const FString Path=AppendPointer(At,TEXT("entries"));
  if (Entries->AsArray().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected a nonempty description.")); }
  return ReadBlocks(Entries,Path,Out,S);
 }

 bool ReadEffect(const FJsonObject& O,const FString& At,FDnd5ePsionicEffect& Effect,bool bParent,FReadState& S)
 {
  if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("cost"),TEXT("concentration"),TEXT("entries"),TEXT("submodes")},At,S)||
      !ReadRequiredString(O,TEXT("name"),At,Effect.Name,S)||!ValidateIdentityText(Effect.Name,AppendPointer(At,TEXT("name")),S)||
      !Description(O,At,Effect.Description,S)) { return false; }

  const bool bHasSubmodes=FindExactField(O,TEXT("submodes")).IsValid();
  if (!bParent&&bHasSubmodes) { return Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(At,TEXT("submodes")),TEXT("Nested submodes are unsupported.")); }
  if (const auto V=FindExactField(O,TEXT("cost")))
  {
   const FString Path=AppendPointer(At,TEXT("cost"));
   TSharedPtr<FJsonObject> Cost;FString Literal;
   if (!RequireObject(V,Path,Cost,S)||!CheckAllowedKeys(*Cost,{TEXT("min"),TEXT("max")},Path,S)||
       !ReadRequiredInteger(*Cost,TEXT("min"),Path,1,MAX_int32,Effect.MinCost,Literal,S)||
       !ReadRequiredInteger(*Cost,TEXT("max"),Path,Effect.MinCost,MAX_int32,Effect.MaxCost,Literal,S)) { return false; }
   Effect.bHasCost=true;
  }
  else if (!bHasSubmodes) { return Fail(S,Codes::MissingRequiredField,AppendPointer(At,TEXT("cost")),TEXT("A mode without submodes needs a psi cost.")); }

  if (const auto V=FindExactField(O,TEXT("concentration")))
  {
   const FString Path=AppendPointer(At,TEXT("concentration"));
   TSharedPtr<FJsonObject> Time;FString Unit;
   auto& Duration=Effect.ConcentrationDuration;
   if (!RequireObject(V,Path,Time,S)||!CheckAllowedKeys(*Time,{TEXT("duration"),TEXT("unit")},Path,S)||
       !ReadRequiredInteger(*Time,TEXT("duration"),Path,1,MAX_int32,Duration.Amount.Integer,Duration.Amount.SourceLiteral,S)||
       !ReadRequiredString(*Time,TEXT("unit"),Path,Unit,S)) { return false; }
   Duration.Amount.Kind=EDnd5eNumberKind::Integer;
   if (Unit.Equals(TEXT("rnd"),ESearchCase::CaseSensitive)) { Duration.Unit=EDnd5eTimeUnit::Round; }
   else if (Unit.Equals(TEXT("min"),ESearchCase::CaseSensitive)) { Duration.Unit=EDnd5eTimeUnit::Minute; }
   else if (Unit.Equals(TEXT("hr"),ESearchCase::CaseSensitive)) { Duration.Unit=EDnd5eTimeUnit::Hour; }
   else { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Path,TEXT("unit")),TEXT("Unsupported psionic concentration unit.")); }
   Effect.bRequiresConcentration=true;
  }
  return true;
 }

 bool ReadDiscipline(const FJsonObject& O,const FString& At,FDnd5ePsionic& Out,FReadState& S)
 {
  FString Focus;
  if (!ReadRequiredString(O,TEXT("order"),At,Out.Order,S)||!ValidateIdentityText(Out.Order,AppendPointer(At,TEXT("order")),S)||
      !ReadRequiredString(O,TEXT("focus"),At,Focus,S)) { return false; }
  const FString FocusPath=AppendPointer(At,TEXT("focus"));
  if (Focus.TrimStartAndEnd().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,FocusPath,TEXT("Expected focus text.")); }
  if (!ReadContent(FindExactField(O,TEXT("focus")),FocusPath,Out.Focus.AddDefaulted_GetRef(),S)) { return false; }
  const TArray<TSharedPtr<FJsonValue>>* Modes=nullptr;
  if (!ReadRequiredArray(O,TEXT("modes"),At,Modes,S)) { return false; }
  const FString Path=AppendPointer(At,TEXT("modes"));
  if (Modes->IsEmpty()||Modes->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected 1 to 1024 modes.")); }
  for (int32 I=0;I<Modes->Num();++I)
  {
   const FString P=AppendPointer(Path,FString::FromInt(I));
   TSharedPtr<FJsonObject> M;
   auto& Mode=Out.Modes.AddDefaulted_GetRef();
   if (!RequireObject((*Modes)[I],P,M,S)||!ReadEffect(*M,P,Mode.Effect,true,S)) { return false; }
   if (const auto V=FindExactField(*M,TEXT("submodes")))
   {
    const FString Subpath=AppendPointer(P,TEXT("submodes"));
    const TArray<TSharedPtr<FJsonValue>>* Subs=nullptr;
    if (!RequireArray(V,Subpath,Subs,S)) { return false; }
    if (Subs->IsEmpty()||Subs->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,Subpath,TEXT("Expected 1 to 1024 submodes.")); }
    for (int32 J=0;J<Subs->Num();++J)
    {
     const FString Q=AppendPointer(Subpath,FString::FromInt(J));
     TSharedPtr<FJsonObject> Sub;
     if (!RequireObject((*Subs)[J],Q,Sub,S)||!ReadEffect(*Sub,Q,Mode.Submodes.AddDefaulted_GetRef(),false,S)) { return false; }
    }
   }
  }
  return true;
 }

 bool ReadRecord(const TSharedPtr<FJsonValue>& Row,const FString& At,FDnd5ePsionic& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;FString Type;
  auto& Identity=Out.Identity;Identity.Category=Dnd5e::Category::Psionic;Identity.bHasSource=true;
  S.SourceId.Reset();
  if (!RequireObject(Row,At,O,S)||!ReadRequiredString(*O,TEXT("name"),At,Identity.Name,S)||
      !ReadRequiredString(*O,TEXT("source"),At,Identity.SourceId,S)||!ReadRequiredString(*O,TEXT("type"),At,Type,S)) { return false; }
  if (!Dnd5e::Psionics::TryMakeId(S.Context.DatasetNamespace,Identity,Out.Header.RecordId))
  { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid psionic identity.")); }
  S.SourceId=Identity.SourceId;Out.Header.DisplayName=Identity.Name;
  auto& Origin=Out.Header.Provenance.AddDefaulted_GetRef();
  Origin.SourceId=S.SourceId;Origin.RelativeFilePath=S.Context.RelativeFilePath;Origin.JsonPointer=At;
  if (!SerializeValue(Row,Out.SourceRecordJson,At,S)||!ReadSourceMemberships(*O,At,Origin.Memberships,S)) { return false; }
  Origin.AdditionalMetadataJson=Out.SourceRecordJson;
  if (const auto Page=FindExactField(*O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),Origin.Page,S)) { return false; }
  if (!Description(*O,At,Out.Description,S)) { return false; }
  if (Type.Equals(TEXT("D"),ESearchCase::CaseSensitive))
  {
   Out.Kind=EDnd5ePsionicKind::Discipline;
   if (!ReadDiscipline(*O,At,Out,S)) { return false; }
  }
  else if (Type.Equals(TEXT("T"),ESearchCase::CaseSensitive))
  {
   Out.Kind=EDnd5ePsionicKind::Talent;
   for (const TCHAR* Key:{TEXT("order"),TEXT("focus"),TEXT("modes")})
   {
    if (FindExactField(*O,Key)) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,Key),TEXT("A talent cannot declare discipline fields.")); }
   }
  }
  else { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("type")),TEXT("Expected D for a discipline or T for a talent.")); }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("type"),TEXT("order"),TEXT("entries"),
   TEXT("focus"),TEXT("modes"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  for (const auto& Key:GrantValues::Keys(*O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString Path=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,Path,TEXT("Psionic inheritance is unsupported.")); }
   auto& Field=Out.PreservedFields.AddDefaulted_GetRef();Field.Field=Key;Field.Metadata=MakeContentMetadata(Path,S);
   if (!SerializeValue(FindExactField(*O,*Key),Field.SourceJson,Path,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Psionics.PreservedDeclaration"),Path,TEXT("Unknown psionic declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonPsionicReadResult FDnd5eJsonPsionicReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonPsionicReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty()||Documents.Num()>1024)
 {
  auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;
  D.Code=TEXT("Dnd5e.Psionics.InvalidInput");D.Message=TEXT("Supply 1 to 1024 documents.");return Result;
 }
 TArray<FDnd5ePsionic> Records;
 int64 Total=0;
 for (const auto& Document:Documents)
 {
  FReadState S{Document.Context,Document.JsonText,Result.Diagnostics,FString{}};
  Total+=Document.JsonText.Len();
  if (Total>67108864) { Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Psionic document size limit exceeded."));return Result; }
  TSharedPtr<FJsonValue> Root;TSharedPtr<FJsonObject> Object;
  const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
  if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),Object,S)||
      !CheckAllowedKeys(*Object,{TEXT("_meta"),TEXT("psionic")},TEXT(""),S)||!ReadRequiredArray(*Object,TEXT("psionic"),TEXT(""),Rows,S)) { return Result; }
  if (Rows->Num()>100000-Records.Num()) { Fail(S,Codes::ResourceLimitExceeded,TEXT("/psionic"),TEXT("Psionic row limit exceeded."));return Result; }
  for (int32 I=0;I<Rows->Num();++I)
  {
   const FString At=FString::Printf(TEXT("/psionic/%d"),I);
   if (!Psionics::ReadRecord((*Rows)[I],At,Records.AddDefaulted_GetRef(),S)) { return Result; }
  }
 }
 FDnd5ePsionicCatalog Validation;TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);Result.Status=EDnd5eJsonReadStatus::Success;return Result;
}
