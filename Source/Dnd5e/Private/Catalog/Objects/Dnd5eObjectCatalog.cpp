// Developed by Neko Creative Technologies
#include "Catalog/Objects/Dnd5eObjectCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Objects
{
 bool ValidConfiguration(const FDnd5eObjectRecord& R)
 {
  using Dnd5e::OptionValidation::Inlines;
  const auto& Id=R.Header.RecordId;
  if (R.Kind==EDnd5eObjectKind::Unspecified||R.Kind>EDnd5eObjectKind::Other||R.bVariableSize!=R.Sizes.IsEmpty()) { return false; }
  TSet<EDnd5eSize> Sizes;
  for (const auto Size:R.Sizes)
  {
   if (Size==EDnd5eSize::Unspecified||Size>EDnd5eSize::Gargantuan||Sizes.Contains(Size)) { return false; }
   Sizes.Add(Size);
  }
  for (const auto* Stat:{&R.ArmorClass,&R.HitPoints})
  {
   if (Stat->bHasValue?Stat->Value<0||!Stat->Special.IsEmpty():Stat->Value!=0||Stat->Special.IsEmpty()||!Inlines(Id,Stat->Special)) { return false; }
  }
  const TSet<FGameplayTag> ValidAbilities={Dnd5e::Ability::Strength,Dnd5e::Ability::Dexterity,Dnd5e::Ability::Constitution,
   Dnd5e::Ability::Intelligence,Dnd5e::Ability::Wisdom,Dnd5e::Ability::Charisma};
  TSet<FGameplayTag> Seen;
  for (const auto& Value:R.Abilities)
  {
   if (!ValidAbilities.Contains(Value.Ability)||Seen.Contains(Value.Ability)||Value.Score<1||Value.Score>30) { return false; }
   Seen.Add(Value.Ability);
  }
  TSet<FString> Modes;
  for (const auto& Speed:R.Speeds)
  {
   const auto& N=Speed.Distance.Amount;
   if (Modes.Contains(Speed.Mode)||(Speed.Mode!=TEXT("walk")&&Speed.Mode!=TEXT("fly")&&Speed.Mode!=TEXT("climb")&&
       Speed.Mode!=TEXT("swim")&&Speed.Mode!=TEXT("burrow"))) { return false; }
   Modes.Add(Speed.Mode);
   if (Speed.bEqualsWalk) { if (Speed.Mode==TEXT("walk")) { return false; }continue; }
   if (Speed.Distance.Unit!=EDnd5eDistanceUnit::Feet||
       (N.Kind==EDnd5eNumberKind::Integer?N.Integer<0:N.Kind!=EDnd5eNumberKind::Decimal||!FMath::IsFinite(N.Decimal)||N.Decimal<0)) { return false; }
  }
  if (R.Senses.ContainsByPredicate([](const FString& S){return S.TrimStartAndEnd().IsEmpty();})) { return false; }
  for (const auto* List:{&R.DamageVulnerabilities,&R.DamageResistances,&R.DamageImmunities,&R.ConditionImmunities})
  {
   using K=EDnd5eCreatureDefenseEntryKind;
   if (List->Presence!=EDnd5eValuePresence::Present&&!List->Entries.IsEmpty()) { return false; }
   for (int32 I=0;I<List->Entries.Num();++I)
   {
    const auto& E=List->Entries[I];
    if (E.ParentIndex!=INDEX_NONE&&(E.ParentIndex<0||E.ParentIndex>=I||List->Entries[E.ParentIndex].Kind!=K::Group)) { return false; }
    if (E.Kind>K::Special||(E.Kind==K::Type&&E.SourceToken.TrimStartAndEnd().IsEmpty())||(E.Kind==K::Special&&E.Special.IsEmpty())||
        !Inlines(Id,E.Special)||!Inlines(Id,E.Note)||!Inlines(Id,E.PreNote)) { return false; }
   }
  }
  const auto ValidToken=[](const FDnd5eMediaReference& T)
  { return T.Kind==EDnd5eMediaReferenceKind::DatasetRelative&&T.Url.IsEmpty()&&Dnd5eMedia::IsDatasetRelativePath(T.RelativePath); };
  if (R.Token.Kind==EDnd5eMediaReferenceKind::Unspecified)
  {
   if (!R.Token.RelativePath.IsEmpty()||!R.Token.Url.IsEmpty()||R.bCustomToken||!R.TokenCredit.IsEmpty()) { return false; }
  }
  else if (!ValidToken(R.Token)) { return false; }
  for (const auto& T:R.AlternateTokens) { if (!ValidToken(T)) { return false; } }
  for (const auto& S:R.ReprintSelectors)
  {
   FDnd5eRecordId Target;if (!TryMakeId(Id.DatasetNamespace,S,Target)||Target==Id) { return false; }
  }
  for (const auto& A:R.Actions)
  {
   if (A.Name.IsEmpty()||!Inlines(Id,A.Name)) { return false; }
   if (A.AttackMode.IsValid())
   {
    if ((A.AttackMode!=Dnd5e::Attack::Mode::Melee&&A.AttackMode!=Dnd5e::Attack::Mode::Ranged)||!A.Description.IsEmpty()||
        A.AttackEntries.IsEmpty()||A.HitEntries.IsEmpty()) { return false; }
   }
   else if (A.Description.IsEmpty()||!A.AttackEntries.IsEmpty()||!A.HitEntries.IsEmpty()) { return false; }
   for (const auto* B:{&A.Description,&A.AttackEntries,&A.HitEntries})
   { if (!UDnd5eContentValidationLibrary::ValidateContent(Id,*B).bValid) { return false; } }
  }
  return true;
 }
}

bool FDnd5eObjectCatalog::ReplaceRecords(const TArray<FDnd5eObjectRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Objects.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Object record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Objects::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate object identity.")); }
  if (!Dnd5e::Objects::ValidConfiguration(R)) { return Fail(TEXT("Invalid object statistics, media, actions or reprints.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid object Content.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eObjectCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eObjectRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eObjectCatalog::QueryIds(const FString& Namespace,EDnd5eObjectKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eObjectKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eObjectCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,Dnd5e::Category::Object,Dnd5e::Objects::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eObjectCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eObjectRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Object,Dnd5e::Objects::TryMakeId,*this);
}
