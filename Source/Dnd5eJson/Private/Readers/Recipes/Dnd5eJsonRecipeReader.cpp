// Developed by Neko Creative Technologies
#include "Readers/Recipes/Dnd5eJsonRecipeReader.h"
#include "Catalog/Recipes/Dnd5eRecipeCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Recipes/Dnd5eJsonRecipeLines.h"

namespace Dnd5eJsonReader::Recipes
{
 static bool ReadIngredients(const Value& Items,const FString& At,FDnd5eRecipeRecord& R,FReadState& S)
 {
  return Each(Items,At,S,[&](const Value& V,const FString& P)
  {
   TSharedPtr<FJsonObject> O;
   FString Type;
   if (V&&V->Type==EJson::Object&&(!RequireObject(V,P,O,S)||!Text(*O,TEXT("type"),P,Type,S))) { return false; }
   if (Type==TEXT("entries"))
   {
    auto& G=R.Ingredients.AddDefaulted_GetRef();G.Metadata=MakeContentMetadata(P,S);
    FString Name;
    if (!CheckAllowedKeys(*O,{TEXT("type"),TEXT("name"),TEXT("page"),TEXT("entries")},P,S)||
        !Text(*O,TEXT("name"),P,Name,S)||!ReadInlines(Name,AppendPointer(P,TEXT("name")),G.Heading,S)) { return false; }
    const auto Page=FindExactField(*O,TEXT("page"));
    FString Token;
    if (Page&&Page->Type==EJson::Number&&Page->TryGetString(Token)&&Token==TEXT("0"))
    {
     AddDiagnostic(S,EDnd5eDiagnosticSeverity::Info,TEXT("Dnd5e.Recipes.UnspecifiedPage"),AppendPointer(P,TEXT("page")),
      TEXT("Ingredient section page zero retained in source evidence and left unspecified."));
    }
    else if (Page&&!ReadPage(Page,AppendPointer(P,TEXT("page")),G.Metadata.Page,S)) { return false; }
    return Each(FindExactField(*O,TEXT("entries")),AppendPointer(P,TEXT("entries")),S,[&](const Value& Child,const FString& Path)
    { return ReadLine(Child,Path,G.Lines.AddDefaulted_GetRef(),S); });
   }
   if (R.Ingredients.IsEmpty()||!R.Ingredients.Last().Heading.IsEmpty())
   { R.Ingredients.AddDefaulted_GetRef().Metadata=MakeContentMetadata(At,S); }
   return ReadLine(V,P,R.Ingredients.Last().Lines.AddDefaulted_GetRef(),S);
  });
 }

 static bool ReadServings(const Value& V,const FString& At,FDnd5eRecipeServings& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("exact"),TEXT("min"),TEXT("max"),TEXT("note")},At,S)) { return false; }
  FString Literal;
  if (FindExactField(*O,TEXT("exact")))
  {
   if (FindExactField(*O,TEXT("min"))||FindExactField(*O,TEXT("max")))
   { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Serving counts cannot combine exact and range.")); }
   if (!ReadRequiredInteger(*O,TEXT("exact"),At,1,MAX_int32,Out.Exact,Literal,S)) { return false; }
  }
  else if (!ReadRequiredInteger(*O,TEXT("min"),At,1,MAX_int32,Out.Minimum,Literal,S)||
           !ReadRequiredInteger(*O,TEXT("max"),At,Out.Minimum,MAX_int32,Out.Maximum,Literal,S)) { return false; }
  FString Note;
  return !FindExactField(*O,TEXT("note"))||(Text(*O,TEXT("note"),At,Note,S)&&ReadInlines(Note,AppendPointer(At,TEXT("note")),Out.Note,S));
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eRecipeRecord& R,FReadState& S)
 {
  auto& Origin=R.Header.Provenance[0];
  R.Header.DisplayName=R.Identity.Name;R.SourceRecordJson=Origin.AdditionalMetadataJson;
  if (!ReadSourceMemberships(O,At,Origin.Memberships,S)||!ReadSourceCitations(O,TEXT("otherSources"),At,R.OtherSources,S)||
      !Strings(O,TEXT("alias"),At,R.Aliases,S)||!Strings(O,TEXT("dishTypes"),At,R.DishTypes,S)||
      !Strings(O,TEXT("allergenGroups"),At,R.AllergenGroups,S)||!Strings(O,TEXT("miscTags"),At,R.MiscTags,S)) { return false; }
  if (FindExactField(O,TEXT("type"))&&!Text(O,TEXT("type"),At,R.RecipeType,S)) { return false; }
  if (FindExactField(O,TEXT("diet")))
  {
   FString Code;if (!Text(O,TEXT("diet"),At,Code,S)) { return false; }
   if (Code==TEXT("V")) { R.Diet=EDnd5eRecipeDiet::Vegan; }
   else if (Code==TEXT("C")) { R.Diet=EDnd5eRecipeDiet::Vegetarian; }
   else if (Code==TEXT("X")) { R.Diet=EDnd5eRecipeDiet::Omnivore; }
   else { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("diet")),TEXT("Unknown recipe diet code.")); }
  }
  if (const auto Makes=FindExactField(O,TEXT("makes")))
  {
   if (Makes->Type==EJson::Number)
   { int32 Count;if (!ReadRequiredInteger(O,TEXT("makes"),At,1,MAX_int32,Count,R.Makes,S)) { return false; } }
   else if (!Text(O,TEXT("makes"),At,R.Makes,S)) { return false; }
  }
  const auto Serves=FindExactField(O,TEXT("serves"));
  if (Serves&&!ReadServings(Serves,AppendPointer(At,TEXT("serves")),R.Serves,S)) { return false; }
  if (!ReadIngredients(FindExactField(O,TEXT("ingredients")),AppendPointer(At,TEXT("ingredients")),R,S)) { return false; }
  const auto Equipment=FindExactField(O,TEXT("equipment"));
  if (Equipment&&!Each(Equipment,AppendPointer(At,TEXT("equipment")),S,[&](const Value& V,const FString& P)
      { return ReadLine(V,P,R.Equipment.AddDefaulted_GetRef(),S); })) { return false; }
  Value Steps;
  if (!ReadRequiredValue(O,TEXT("instructions"),EJson::Array,At,Steps,S)||!ReadBlocks(Steps,AppendPointer(At,TEXT("instructions")),R.Instructions,S)) { return false; }
  if (R.Instructions.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("instructions")),TEXT("Expected recipe instructions.")); }
  const auto Notes=FindExactField(O,TEXT("noteCook"));
  if (Notes&&!ReadBlocks(Notes,AppendPointer(At,TEXT("noteCook")),R.CooksNotes,S)) { return false; }
  for (const TCHAR* Key:{TEXT("hasFluff"),TEXT("hasFluffImages")})
  {
   if (!FindExactField(O,Key)) { continue; }
   bool bFlag=false;if (!ReadOptionalBool(O,Key,At,bFlag,S)) { return false; }
   auto& Hint=FCString::Strcmp(Key,TEXT("hasFluff"))==0?R.SupplementaryTextHint:R.SupplementaryImagesHint;
   Hint=bFlag?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
  }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("type"),TEXT("alias"),TEXT("dishTypes"),TEXT("diet"),
   TEXT("allergenGroups"),TEXT("miscTags"),TEXT("makes"),TEXT("serves"),TEXT("ingredients"),TEXT("equipment"),TEXT("instructions"),
   TEXT("noteCook"),TEXT("otherSources"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported primary recipe inheritance.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Recipes.PreservedDeclaration"),P,TEXT("Unknown recipe declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonRecipeReadResult FDnd5eJsonRecipeReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eRecipeRecord,FDnd5eJsonRecipeReadResult,FDnd5eRecipeCatalog>(
  Documents,{{TEXT("recipe"),TEXT("recipeFluff"),Dnd5e::Category::Recipe}},TEXT("Dnd5e.Recipes.InvalidInput"),
  Dnd5e::Recipes::TryMakeId,Dnd5eJsonReader::Recipes::ReadPrimary,true);
}
