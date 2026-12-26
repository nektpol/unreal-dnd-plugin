// Developed by Neko Creative Technologies
#include "Loot/Dnd5eLootLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

namespace Dnd5e::Loot
{
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(Individual,"Dnd5e.Category.Loot.Individual","Loot category Individual");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hoard,"Dnd5e.Category.Loot.Hoard","Loot category Hoard");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(Dragon,"Dnd5e.Category.Loot.Dragon","Loot category Dragon");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gems,"Dnd5e.Category.Loot.Gems","Loot category Gems");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(ArtObjects,"Dnd5e.Category.Loot.ArtObjects","Loot category ArtObjects");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(MagicItems,"Dnd5e.Category.Loot.MagicItems","Loot category MagicItems");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(DragonMundaneItems,"Dnd5e.Category.Loot.DragonMundaneItems","Loot category DragonMundaneItems");

 EDnd5eLootKind KindOf(FGameplayTag Category)
 {
  if (Category==Individual) { return EDnd5eLootKind::Individual; }
  if (Category==Hoard) { return EDnd5eLootKind::Hoard; }
  if (Category==Dragon) { return EDnd5eLootKind::Dragon; }
  if (Category==Gems) { return EDnd5eLootKind::Gems; }
  if (Category==ArtObjects) { return EDnd5eLootKind::ArtObjects; }
  if (Category==MagicItems) { return EDnd5eLootKind::MagicItems; }
  if (Category==DragonMundaneItems) { return EDnd5eLootKind::DragonMundaneItems; }
  return EDnd5eLootKind::Unspecified;
 }

 FString KindLabel(EDnd5eLootKind Kind)
 {
  switch (Kind)
  {
   case EDnd5eLootKind::Individual:return TEXT("Individual treasure");
   case EDnd5eLootKind::Hoard:return TEXT("Treasure hoard");
   case EDnd5eLootKind::Dragon:return TEXT("Dragon hoard");
   case EDnd5eLootKind::Gems:return TEXT("Gemstones");
   case EDnd5eLootKind::ArtObjects:return TEXT("Art objects");
   case EDnd5eLootKind::MagicItems:return TEXT("Magic items");
   case EDnd5eLootKind::DragonMundaneItems:return TEXT("Mundane dragon items");
   default:return {};
  }
 }

 bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
 {
  Out={};
  if (KindOf(Selector.Category)==EDnd5eLootKind::Unspecified) { return false; }
  return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Selector.Category,TEXT("dnd5e:loot:v1:"));
 }

 bool ParseAmount(const FString& Expression,FDnd5eLootAmount& Out)
 {
  Out={};
  if (Expression.IsEmpty()||Expression.Len()>64) { return false; }
  int32 At=0;
  auto ReadDigits=[&](int32& Number)
  {
   const int32 Start=At;
   Number=0;
   while (At<Expression.Len()&&Expression[At]>=TEXT('0')&&Expression[At]<=TEXT('9'))
   {
    const int32 Digit=Expression[At++]-TEXT('0');
    if (Number>(MAX_int32-Digit)/10) { return false; }
    Number=Number*10+Digit;
   }
   return At>Start;
  };
  FDnd5eLootAmount Parsed;
  int32 First=0;
  if (!ReadDigits(First)||First==0) { return false; }
  if (At==Expression.Len()) { Parsed.Modifier=First; }
  else
  {
   if (Expression[At++]!=TEXT('d')||!ReadDigits(Parsed.DieSize)||Parsed.DieSize<2||First>MAX_int32/Parsed.DieSize) { return false; }
   Parsed.DiceCount=First;
   const int32 Upper=First*Parsed.DieSize;
   if (At<Expression.Len()&&Expression[At]==TEXT('*'))
   {
    ++At;
    if (!ReadDigits(Parsed.Multiplier)||Parsed.Multiplier==0||Parsed.Multiplier>MAX_int32/Upper) { return false; }
   }
   if (At<Expression.Len()&&(Expression[At]==TEXT('+')||Expression[At]==TEXT('-')))
   {
    const bool bNegative=Expression[At++]==TEXT('-');
    int32 Delta;
    if (!ReadDigits(Delta)) { return false; }
    Parsed.Modifier=bNegative?-Delta:Delta;
    if (Delta>(bNegative?First*Parsed.Multiplier:MAX_int32-Upper*Parsed.Multiplier)) { return false; }
   }
   if (At!=Expression.Len()) { return false; }
  }
  Parsed.Expression=Expression;
  Out=MoveTemp(Parsed);
  return true;
 }
}

namespace
{
 template<typename T>
 bool Lookup(const TArray<T>& Entries,int32 Roll,T& Out)
 {
  Out={};
  if (Roll<1) { return false; }
  for (const auto& Entry:Entries)
  {
   if (Entry.Minimum<=Roll&&Roll<=Entry.Maximum) { Out=Entry;return true; }
  }
  return false;
 }
}

bool UDnd5eLootLibrary::FindLootRow(const FDnd5eLootRecord& Record,int32 Roll,FDnd5eLootRow& Out)
{
 Out={};
 if (Roll<1) { return false; }
 for (const auto& Row:Record.Rows)
 {
  if (Row.Result.Minimum<=Roll&&Roll<=Row.Result.Maximum) { Out=Row;return true; }
 }
 return false;
}

bool UDnd5eLootLibrary::FindLootSubrow(const FDnd5eLootRow& Row,int32 Roll,FDnd5eLootEntry& Out)
{
 return Lookup(Row.Subtable,Roll,Out);
}

bool UDnd5eLootLibrary::FindLootType(const FDnd5eLootGrant& Grant,int32 Roll,FDnd5eLootTypeOption& Out)
{
 return Lookup(Grant.TypeTable,Roll,Out);
}

bool UDnd5eLootLibrary::CollectLootReferences(const FDnd5eLootRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Loot::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid loot identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 const auto Collect=[&](const FDnd5eLootEntry& Entry,const FString& Path)
 {
  if (!Inlines(Owner,Entry.Label,Path+TEXT("/Label"),Out,Diagnostics)) { return false; }
  for (int32 Index=0;Index<Entry.Choice.Items.Num();++Index)
  {
   const auto& Item=Entry.Choice.Items[Index];
   const FString Uid=Item.Name+(Item.bHasSource?TEXT("|")+Item.SourceId:FString{});
   if (!Selector(Owner,Item,Path+FString::Printf(TEXT("/Choice/Items/%d"),Index),Uid,Out,Diagnostics)) { return false; }
  }
  return true;
 };
 for (int32 I=0;I<Owner.Rows.Num();++I)
 {
  const auto& Row=Owner.Rows[I];
  const FString Path=FString::Printf(TEXT("/Rows/%d"),I);
  if (!Collect(Row.Result,Path+TEXT("/Result"))) { return false; }
  for (int32 J=0;J<Row.Subtable.Num();++J)
  {
   if (!Collect(Row.Subtable[J],Path+FString::Printf(TEXT("/Subtable/%d"),J))) { return false; }
  }
 }
 for (int32 I=0;I<Owner.Reprints.Num();++I)
 {
  const auto& Target=Owner.Reprints[I];
  FDnd5eRecordId TargetId;
  const FString Path=FString::Printf(TEXT("/Reprints/%d"),I);
  if (!Dnd5e::Loot::TryMakeId(Id.DatasetNamespace,Target,TargetId)||TargetId==Id)
  { return CollectionFailure(Owner,Path,TEXT("Expected a distinct qualified loot reprint."),Diagnostics); }
  if (!Selector(Owner,Target,Path,Target.Name+TEXT("|")+Target.SourceId,Out,Diagnostics,&TargetId)) { return false; }
 }
 Occurrences=MoveTemp(Out);
 return true;
}
