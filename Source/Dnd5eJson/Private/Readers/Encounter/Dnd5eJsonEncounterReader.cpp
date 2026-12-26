// Developed by Neko Creative Technologies
#include "Readers/Encounter/Dnd5eJsonEncounterReader.h"
#include "Catalog/Encounter/Dnd5eEncounterCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Encounter
{
 using namespace PublicationFields;

 using JsonObject=TSharedPtr<FJsonObject>;

 static bool Invalid(const FString& At,FReadState& S,const TCHAR* Reason)
 {
  return Fail(S,Codes::InvalidFieldValue,At,Reason);
 }

 static bool ReadBand(const Value& V,const FString& At,FDnd5eEncounterTable& B,FReadState& S)
 {
  JsonObject O;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("diceExpression"),TEXT("minlvl"),TEXT("maxlvl"),TEXT("page"),
      TEXT("caption"),TEXT("captionPrefix"),TEXT("captionSuffix"),TEXT("rollAttitude"),TEXT("table"),TEXT("footnotes")},At,S)) { return false; }
  B.Metadata=MakeContentMetadata(At,S);
  if (!Text(*O,TEXT("diceExpression"),At,B.DiceExpression,S)) { return false; }
  if (!Dnd5e::Encounter::DiceBounds(B.DiceExpression,B.RollMinimum,B.RollMaximum))
  { return Invalid(AppendPointer(At,TEXT("diceExpression")),S,TEXT("Expected a bounded sum of dice.")); }
  FString Literal;
  if (FindExactField(*O,TEXT("minlvl"))||FindExactField(*O,TEXT("maxlvl")))
  {
   if (!ReadRequiredInteger(*O,TEXT("minlvl"),At,1,20,B.MinLevel,Literal,S)||
       !ReadRequiredInteger(*O,TEXT("maxlvl"),At,B.MinLevel,20,B.MaxLevel,Literal,S)) { return false; }
  }
  if (FindExactField(*O,TEXT("page"))&&!ReadRequiredInteger(*O,TEXT("page"),At,1,MAX_int32,B.Page,Literal,S)) { return false; }
  if (!ReadOptionalBool(*O,TEXT("rollAttitude"),At,B.bRollAttitude,S)) { return false; }
  for (const TCHAR* Key:{TEXT("caption"),TEXT("captionPrefix"),TEXT("captionSuffix")})
  {
   if (!FindExactField(*O,Key)) { continue; }
   FString& Field=FCString::Strcmp(Key,TEXT("caption"))==0?B.Caption:
    FCString::Strcmp(Key,TEXT("captionPrefix"))==0?B.CaptionPrefix:B.CaptionSuffix;
   if (!Text(*O,Key,At,Field,S)) { return false; }
  }
  if (const auto Notes=FindExactField(*O,TEXT("footnotes")))
  {
   if (!Each(Notes,AppendPointer(At,TEXT("footnotes")),S,[&](const Value& N,const FString& Path)
   {
    auto& Note=B.Footnotes.AddDefaulted_GetRef();
    Note.Metadata=MakeContentMetadata(Path,S);
    FString Label;
    return GrantValues::Text(N,Path,Label,S)&&ReadInlines(Label,Path,Note.Text,S);
   })) { return false; }
  }
  int32 Next=B.RollMinimum;
  if (!Each(FindExactField(*O,TEXT("table")),AppendPointer(At,TEXT("table")),S,[&](const Value& Item,const FString& P)
  {
   JsonObject Row;
   if (!RequireObject(Item,P,Row,S)||!CheckAllowedKeys(*Row,{TEXT("min"),TEXT("max"),TEXT("result"),TEXT("resultAttitude")},P,S)) { return false; }
   auto& E=B.Rows.AddDefaulted_GetRef();
   E.Metadata=MakeContentMetadata(P,S);
   const int32 Floor=B.RollMaximum==100?0:1;
   if (!ReadRequiredInteger(*Row,TEXT("min"),P,Floor,B.RollMaximum,E.Minimum,Literal,S)||
       !ReadRequiredInteger(*Row,TEXT("max"),P,Floor,B.RollMaximum,E.Maximum,Literal,S)) { return false; }
   if (E.Minimum==0&&E.Maximum!=0) { return Invalid(P,S,TEXT("A percentile interval starting at 00 must end at 00.")); }
   if (E.Minimum==0) { E.Minimum=100; }
   if (E.Maximum==0) { E.Maximum=100;E.bPercentileZero=true; }
   if (E.Minimum!=Next||E.Maximum<E.Minimum) { return Invalid(P,S,TEXT("Gap, overlap or reversed roll interval.")); }
   Next=E.Maximum+1;
   FString Description;
   if (!Text(*Row,TEXT("result"),P,Description,S)||!ReadInlines(Description,AppendPointer(P,TEXT("result")),E.Result,S)) { return false; }
   if (!FindExactField(*Row,TEXT("resultAttitude"))) { return true; }
   if (!B.bRollAttitude) { return Invalid(P,S,TEXT("Attitude requires rollAttitude.")); }
   return (Text(*Row,TEXT("resultAttitude"),P,Description,S)&&ReadInlines(Description,AppendPointer(P,TEXT("resultAttitude")),E.Attitude,S));
  })) { return false; }
  return Next==B.RollMaximum+1||Invalid(At,S,TEXT("Encounter outcomes do not cover the die."));
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eEncounterRecord& R,FReadState& S)
 {
  R.Header.DisplayName=R.Identity.Name;
  R.SourceRecordJson=R.Header.Provenance[0].AdditionalMetadataJson;
  return CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("tables")},At,S)&&
   Each(FindExactField(O,TEXT("tables")),AppendPointer(At,TEXT("tables")),S,[&](const Value& V,const FString& P)
   { return ReadBand(V,P,R.Tables.AddDefaulted_GetRef(),S); });
 }
}

FDnd5eJsonEncounterReadResult FDnd5eJsonEncounterReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonEncounterReadResult Result;
 Result.Status=EDnd5eJsonReadStatus::Failure;
 TMap<FDnd5eRecordId,Publications::FSupplement> Unused;
 TArray<FDnd5eEncounterRecord> Records;
 if (!Publications::ReadRows(Documents,{
  {TEXT("encounter"),nullptr,Dnd5e::Encounter::Publication}},
  TEXT("Dnd5e.Encounter.InvalidInput"),Dnd5e::Encounter::TryMakeId,Dnd5eJsonReader::Encounter::ReadPrimary,Records,Unused,Result.Diagnostics)) { return Result; }
 FDnd5eEncounterCatalog Validation;
 TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);
 Result.Status=EDnd5eJsonReadStatus::Success;
 return Result;
}
