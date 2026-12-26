// Developed by Neko Creative Technologies
#include "Catalog/Loot/Dnd5eLootCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Loot
{
 static bool ValidAmount(const FDnd5eLootAmount& A)
 {
  FDnd5eLootAmount Parsed;
  return ParseAmount(A.Expression,Parsed)&&Parsed.DiceCount==A.DiceCount&&Parsed.DieSize==A.DieSize&&
   Parsed.Multiplier==A.Multiplier&&Parsed.Modifier==A.Modifier;
 }

 static bool ValidRewards(const TArray<FDnd5eLootCurrency>& Coins,const TArray<FDnd5eLootGrant>& Grants)
 {
  TSet<EDnd5eLootCoin> Seen;
  for (const auto& Value:Coins)
  {
   if (Value.Coin==EDnd5eLootCoin::Unspecified||Value.Coin>EDnd5eLootCoin::Platinum||Seen.Contains(Value.Coin)||!ValidAmount(Value.Amount)) { return false; }
   Seen.Add(Value.Coin);
  }
  for (const auto& Grant:Grants)
  {
   if (!ValidAmount(Grant.Amount)) { return false; }
   if (Grant.Kind==EDnd5eLootKind::DragonMundaneItems)
   {
    if (!Grant.TypeTable.IsEmpty()||!Grant.TableCode.IsEmpty()) { return false; }
    continue;
   }
   if (Grant.Kind!=EDnd5eLootKind::Gems&&Grant.Kind!=EDnd5eLootKind::ArtObjects&&Grant.Kind!=EDnd5eLootKind::MagicItems) { return false; }
   if (Grant.TypeTable.IsEmpty()==Grant.TableCode.IsEmpty()) { return false; }
   int32 Next=1;
   for (const auto& Option:Grant.TypeTable)
   {
    if (Option.Minimum!=Next||Option.Maximum<Option.Minimum||Option.Maximum>100||Option.Code.IsEmpty()||
        Option.Rarity.IsEmpty()!=Option.Tier.IsEmpty()) { return false; }
    Next=Option.Maximum+1;
   }
   if (!Grant.TypeTable.IsEmpty()&&Next!=101) { return false; }
  }
  return true;
 }

 static bool ValidEntry(const FDnd5eRecordId& Id,const FDnd5eLootEntry& Entry,int32 Next)
 {
  if (Entry.Minimum!=Next||Entry.Maximum<Next||Entry.Maximum>100000||Entry.SpellLevel < -1||Entry.SpellLevel>9||
      !Dnd5e::OptionValidation::Inlines(Id,Entry.Label)) { return false; }
  const auto& Choice=Entry.Choice;
  if (Choice.Kind==EDnd5eLootChoiceKind::None) { return Choice.Items.IsEmpty()&&Choice.Rarity.IsEmpty(); }
  if (Choice.Kind==EDnd5eLootChoiceKind::Matching) { return Choice.Items.IsEmpty()&&!Choice.Rarity.IsEmpty(); }
  if (Choice.Kind>EDnd5eLootChoiceKind::Group||Choice.Items.IsEmpty()||!Choice.Rarity.IsEmpty()) { return false; }
  for (const auto& Item:Choice.Items)
  { if (Item.Category!=Dnd5e::Category::Item||!PublicationLookup::ValidLink(Item)) { return false; } }
  return true;
 }

 bool ValidConfiguration(const FDnd5eLootRecord& R)
 {
  using Kind=EDnd5eLootKind;
  const auto& Id=R.Header.RecordId;
  if (KindOf(Id.Category)!=R.Kind||R.Kind==Kind::Unspecified||!ValidRewards(R.BaseCoins,R.BaseGrants)) { return false; }
  const bool bChallenge=R.Kind==Kind::Individual||R.Kind==Kind::Hoard;
  const bool bValuable=R.Kind==Kind::Gems||R.Kind==Kind::ArtObjects;
  if (bChallenge?(R.CrMin<0||R.CrMax<R.CrMin||R.CrMax>30):(R.CrMin!=-1||R.CrMax!=-1)) { return false; }
  if ((bValuable?R.ValueGp<=0:R.ValueGp!=0)||(R.Kind==Kind::MagicItems)!=!R.TableCode.IsEmpty()) { return false; }
  if ((R.Kind==Kind::Dragon)!=R.Rows.IsEmpty()||(R.Kind==Kind::Dragon)!=!R.BaseGrants.IsEmpty()||
      (R.Kind==Kind::Dragon||R.Kind==Kind::Hoard)!=!R.BaseCoins.IsEmpty()) { return false; }
  int32 Next=1;
  for (const auto& Row:R.Rows)
  {
   if (!ValidEntry(Id,Row.Result,Next)||!ValidRewards(Row.Coins,Row.Grants)) { return false; }
   if ((R.Kind==Kind::Individual)!=!Row.Coins.IsEmpty()||(R.Kind!=Kind::Hoard&&!Row.Grants.IsEmpty())) { return false; }
   if (bChallenge)
   {
    if (!Row.Result.Label.IsEmpty()||Row.Result.Choice.Kind!=EDnd5eLootChoiceKind::None) { return false; }
   }
   else if (Row.Result.Label.IsEmpty()&&Row.Result.Choice.Kind==EDnd5eLootChoiceKind::None) { return false; }
   if (!Row.Subtable.IsEmpty()&&R.Kind!=Kind::MagicItems) { return false; }
   Next=Row.Result.Maximum+1;
   int32 ChildNext=1;
   for (const auto& Child:Row.Subtable)
   {
    if (!ValidEntry(Id,Child,ChildNext)||Child.Label.IsEmpty()) { return false; }
    ChildNext=Child.Maximum+1;
   }
  }
  if ((bChallenge||R.Kind==Kind::DragonMundaneItems||R.Kind==Kind::MagicItems)&&Next!=101) { return false; }
  for (const auto& Link:R.Reprints)
  {
   FDnd5eRecordId Expected;
   if (Link.Category!=Id.Category||!TryMakeId(Id.DatasetNamespace,Link,Expected)||Expected==Id) { return false; }
  }
  return true;
 }
}

bool FDnd5eLootCatalog::ReplaceRecords(const TArray<FDnd5eLootRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Loot.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Loot record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Loot::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate loot identity.")); }
  if (!Dnd5e::Loot::ValidConfiguration(R)) { return Fail(TEXT("Invalid treasure structure, quantity or roll range.")); }
  for (int32 J=0;J<I;++J)
  {
   const auto& Previous=Values[J];
   if (R.Kind!=Previous.Kind||Id.DatasetNamespace!=Previous.Header.RecordId.DatasetNamespace||
       !Same(R.Identity.SourceId,Previous.Identity.SourceId)) { continue; }
   if (R.CrMin>=0&&R.CrMin<=Previous.CrMax&&Previous.CrMin<=R.CrMax)
   { return Fail(TEXT("Overlapping treasure challenge ranges.")); }
   if ((R.ValueGp>0&&R.ValueGp==Previous.ValueGp)||(!R.TableCode.IsEmpty()&&Same(R.TableCode,Previous.TableCode)))
   { return Fail(TEXT("Duplicate treasure value or magic item type.")); }
  }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eLootCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLootRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eLootCatalog::QueryIds(const FString& Namespace,EDnd5eLootKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eLootKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eLootCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (Dnd5e::Loot::KindOf(S.Category)==EDnd5eLootKind::Unspecified) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::Loot::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eLootCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eLootRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category,Dnd5e::Loot::TryMakeId,*this);
}

bool FDnd5eLootCatalog::FindByType(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,const FString& Type,FDnd5eLootRecord& Out) const
{
 Out={};
 if (Namespace.IsEmpty()||Source.IsEmpty()||Type.IsEmpty()) { return false; }
 for (const auto& R:Records)
 {
  if (R.Kind!=Kind||R.Header.RecordId.DatasetNamespace!=Namespace||!Dnd5e::PublicationLookup::Same(R.Identity.SourceId,Source)) { continue; }
  const FString Code=R.ValueGp>0?FString::FromInt(R.ValueGp):R.TableCode;
  if (Dnd5e::PublicationLookup::Same(Code,Type)) { Out=R;return true; }
 }
 return false;
}

bool FDnd5eLootCatalog::FindByChallenge(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,int32 Challenge,FDnd5eLootRecord& Out) const
{
 Out={};
 if (Challenge<0||Source.IsEmpty()||Namespace.IsEmpty()) { return false; }
 for (const auto& R:Records)
 {
  if (Kind==R.Kind&&R.Header.RecordId.DatasetNamespace==Namespace&&Dnd5e::PublicationLookup::Same(R.Identity.SourceId,Source)&&
      R.CrMin>=0&&R.CrMin<=Challenge&&Challenge<=R.CrMax) { Out=R;return true; }
 }
 return false;
}
