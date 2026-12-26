// Developed by Neko Creative Technologies
#include "Readers/Life/Dnd5eJsonLifeReader.h"
#include "Catalog/Life/Dnd5eLifeCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Life
{
 using namespace PublicationFields;

 using JsonObject=TSharedPtr<FJsonObject>;

 static bool Invalid(const FString& At,FReadState& S,const TCHAR* Reason)
 {
  return Fail(S,Codes::InvalidFieldValue,At,Reason);
 }

 static bool ReadList(const Value& Array,const FString& At,FDnd5eLifeSection& Group,FReadState& S)
 {
  Group.Metadata=MakeContentMetadata(At,S);
  return Each(Array,At,S,[&](const Value& V,const FString& Path)
  {
   auto& Entry=Group.Entries.AddDefaulted_GetRef();
   Entry.Minimum=Entry.Maximum=++Group.Maximum;
   Entry.Metadata=MakeContentMetadata(Path,S);
   FString Description;
   return GrantValues::Text(V,Path,Description,S)&&ReadInlines(Description,Path,Entry.Result,S);
  });
 }

 static bool ReadNameTable(const Value& V,const FString& At,FDnd5eLifeSection& Group,FReadState& S)
 {
  JsonObject O;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("option"),TEXT("diceExpression"),TEXT("table")},At,S)||
      !Text(*O,TEXT("option"),At,Group.Label,S)||!Text(*O,TEXT("diceExpression"),At,Group.DiceExpression,S)) { return false; }
  Group.Metadata=MakeContentMetadata(At,S);
  const FString& Dice=Group.DiceExpression;
  if (!Dice.StartsWith(TEXT("d"),ESearchCase::CaseSensitive)||!Dice.Mid(1).IsNumeric()||
      Dice.Len()>6)
  { return Invalid(AppendPointer(At,TEXT("diceExpression")),S,TEXT("Expected a single die such as d100.")); }
  Group.Maximum=FCString::Atoi(*Dice.Mid(1));
  if (Group.Maximum<2||Group.Maximum>10000||Dice!=FString::Printf(TEXT("d%d"),Group.Maximum))
  { return Invalid(AppendPointer(At,TEXT("diceExpression")),S,TEXT("Invalid name table die.")); }

  int32 Next=1;
  if (!Each(FindExactField(*O,TEXT("table")),AppendPointer(At,TEXT("table")),S,[&](const Value& Row,const FString& Path)
  {
   JsonObject Object;
   if (!RequireObject(Row,Path,Object,S)||!CheckAllowedKeys(*Object,{TEXT("min"),TEXT("max"),TEXT("result")},Path,S)) { return false; }
   auto& Entry=Group.Entries.AddDefaulted_GetRef();
   Entry.Metadata=MakeContentMetadata(Path,S);
   FString Token,Result;
   if (!ReadRequiredInteger(*Object,TEXT("min"),Path,Group.Maximum==100?0:1,Group.Maximum,Entry.Minimum,Token,S)||
       !ReadRequiredInteger(*Object,TEXT("max"),Path,Group.Maximum==100?0:1,Group.Maximum,Entry.Maximum,Token,S)) { return false; }
   if (Entry.Minimum==0)
   {
    if (Entry.Maximum!=0) { return Invalid(Path,S,TEXT("A percentile range starting at 00 must end at 00.")); }
    Entry.Minimum=100;
   }
   if (Entry.Maximum==0) { Entry.Maximum=100;Entry.bPercentileZero=true; }
   if (Entry.Minimum!=Next||Entry.Maximum<Next) { return Invalid(Path,S,TEXT("Gap, overlap or reversed name interval.")); }
   Next=Entry.Maximum+1;
   return Text(*Object,TEXT("result"),Path,Result,S)&&ReadInlines(Result,AppendPointer(Path,TEXT("result")),Entry.Result,S);
  })) { return false; }
  return Next==Group.Maximum+1||Invalid(At,S,TEXT("Name table does not cover every roll."));
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eLifeRecord& R,FReadState& S)
 {
  R.Header.DisplayName=R.Identity.Name;
  R.SourceRecordJson=R.Header.Provenance[0].AdditionalMetadataJson;
  const auto Category=R.Identity.Category;
  if (Category==Dnd5e::Life::NameTable)
  {
   return CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("tables")},At,S)&&
    Each(FindExactField(O,TEXT("tables")),AppendPointer(At,TEXT("tables")),S,[&](const Value& V,const FString& P)
    { return ReadNameTable(V,P,R.Sections.AddDefaulted_GetRef(),S); });
  }
  if (Category==Dnd5e::Life::Trinkets)
  {
   auto& Group=R.Sections.AddDefaulted_GetRef();
   Group.Label=TEXT("Trinkets");
   return ReadList(FindExactField(O,TEXT("table")),At,Group,S);
  }

  R.Subject=R.Identity;
  R.Subject.Name=Dnd5e::Life::SubjectName(R.Identity);
  R.Subject.Category=Dnd5e::Life::SubjectCategory(Category);
  R.bHasSubject=true;
  const bool bClass=Category==Dnd5e::Life::ClassHistory;
  if (bClass)
  {
   if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("reasons"),TEXT("other")},At,S)) { return false; }
  }
  else if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("reasons")},At,S)) { return false; }
  auto& Reasons=R.Sections.AddDefaulted_GetRef();
  Reasons.Label=TEXT("Reasons");
  Reasons.bReasons=true;
  if (!ReadList(FindExactField(O,TEXT("reasons")),AppendPointer(At,TEXT("reasons")),Reasons,S)) { return false; }
  const auto Other=FindExactField(O,TEXT("other"));
  if (!Other) { return true; }
  JsonObject Groups;
  const FString Root=AppendPointer(At,TEXT("other"));
  if (!RequireObject(Other,Root,Groups,S)) { return false; }
  if (Groups->Values.IsEmpty()) { return Invalid(Root,S,TEXT("Expected at least one named list.")); }
  for (const auto& Pair:Groups->Values)
  {
   const FString Label(Pair.Key.Len(),*Pair.Key);
   const FString Path=AppendPointer(Root,Label);
   if (Label.TrimStartAndEnd().IsEmpty()) { return Invalid(Path,S,TEXT("Expected a section label.")); }
   auto& Group=R.Sections.AddDefaulted_GetRef();
   Group.Label=Label;
   if (!ReadList(Pair.Value,Path,Group,S)) { return false; }
  }
  return true;
 }
}

FDnd5eJsonLifeReadResult FDnd5eJsonLifeReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonLifeReadResult Result;
 Result.Status=EDnd5eJsonReadStatus::Failure;
 TMap<FDnd5eRecordId,Publications::FSupplement> Unused;
 TArray<FDnd5eLifeRecord> Records;
 if (!Publications::ReadRows(Documents,{
  {TEXT("name"),nullptr,Dnd5e::Life::NameTable},
  {TEXT("lifeClass"),nullptr,Dnd5e::Life::ClassHistory},
  {TEXT("lifeBackground"),nullptr,Dnd5e::Life::BackgroundHistory},
  {TEXT("lifeTrinket"),nullptr,Dnd5e::Life::Trinkets,TEXT("Trinkets"),TEXT("life.json")}},
  TEXT("Dnd5e.Life.InvalidInput"),Dnd5e::Life::TryMakeId,Dnd5eJsonReader::Life::ReadPrimary,Records,Unused,Result.Diagnostics)) { return Result; }
 FDnd5eLifeCatalog Validation;
 TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);
 Result.Status=EDnd5eJsonReadStatus::Success;
 return Result;
}
