// Developed by Neko Creative Technologies
#include "Catalog/Recipes/Dnd5eRecipeCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Recipes
{
 bool ValidConfiguration(const FDnd5eRecipeRecord& R)
 {
  using Dnd5e::OptionValidation::Inlines;
  const auto& Id=R.Header.RecordId;
  const auto& S=R.Serves;
  if (R.Diet>EDnd5eRecipeDiet::Omnivore||R.Ingredients.IsEmpty()||R.Instructions.IsEmpty()||!Inlines(Id,S.Note)) { return false; }
  if (S.Exact<0||S.Minimum<0||S.Maximum<S.Minimum||(S.Exact>0&&S.Maximum>0)||
      (S.Minimum==0&&S.Maximum>0)||(S.Exact==0&&S.Maximum==0&&!S.Note.IsEmpty())) { return false; }
  for (const auto* List:{&R.Aliases,&R.DishTypes,&R.AllergenGroups,&R.MiscTags})
  { for (const auto& Item:*List) { if (Item.TrimStartAndEnd().IsEmpty()) { return false; } } }
  const auto ValidLine=[&](const FDnd5eRecipeLine& L)
  {
   if (L.SourceText.TrimStartAndEnd().IsEmpty()||L.Display.IsEmpty()||L.Amounts.Num()>5||!Inlines(Id,L.Display)) { return false; }
   for (const auto& N:L.Amounts)
   {
    if (N.Kind==EDnd5eNumberKind::Integer?N.Integer<=0:N.Kind!=EDnd5eNumberKind::Decimal||!FMath::IsFinite(N.Decimal)||N.Decimal<=0) { return false; }
   }
   return true;
  };
  for (const auto& G:R.Ingredients)
  {
   if (G.Lines.IsEmpty()||!Inlines(Id,G.Heading)) { return false; }
   for (const auto& L:G.Lines) { if (!ValidLine(L)) { return false; } }
  }
  for (const auto& L:R.Equipment) { if (!ValidLine(L)) { return false; } }
  return true;
 }
}

bool FDnd5eRecipeCatalog::ReplaceRecords(const TArray<FDnd5eRecipeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Recipes.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Recipe record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Recipes::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate recipe identity.")); }
  if (!Dnd5e::Recipes::ValidConfiguration(R)) { return Fail(TEXT("Invalid recipe quantities, groups or servings.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Instructions).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.CooksNotes).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid recipe Content.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eRecipeCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eRecipeRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eRecipeCatalog::QueryIds(const FString& Namespace,EDnd5eRecipeDiet Diet) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Diet==EDnd5eRecipeDiet::Unspecified||Diet==R.Diet)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eRecipeCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,Dnd5e::Category::Recipe,Dnd5e::Recipes::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eRecipeCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eRecipeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Recipe,Dnd5e::Recipes::TryMakeId,*this);
}
