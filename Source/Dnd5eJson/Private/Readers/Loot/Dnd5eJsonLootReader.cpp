// Developed by Neko Creative Technologies
#include "Readers/Loot/Dnd5eJsonLootReader.h"
#include "Catalog/Loot/Dnd5eLootCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Loot
{
 using namespace PublicationFields;

 using Kind=EDnd5eLootKind;
 using JsonObject=TSharedPtr<FJsonObject>;

 static bool Invalid(const FString& At,FReadState& S,const TCHAR* Reason)
 {
  return Fail(S,Codes::InvalidFieldValue,At,Reason);
 }

 static bool Amount(const Value& V,const FString& At,FDnd5eLootAmount& Out,FReadState& S)
 {
  FString Formula;
  if (V&&V->Type==EJson::Number)
  {
   int32 Count;
   if (!V->TryGetString(Formula)||!TryParseBoundedIntegerToken(Formula,1,MAX_int32,Count))
   { return Invalid(At,S,TEXT("Expected a positive whole number.")); }
   Formula=FString::FromInt(Count);
  }
  else if (!GrantValues::Text(V,At,Formula,S)) { return false; }
  return Dnd5e::Loot::ParseAmount(Formula,Out)||Invalid(At,S,TEXT("Invalid or overflowing treasure quantity."));
 }

 static bool Coins(const FJsonObject& O,const FString& At,TArray<FDnd5eLootCurrency>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("coins"));
  if (!V) { return true; }
  JsonObject Values;
  const FString P=AppendPointer(At,TEXT("coins"));
  if (!RequireObject(V,P,Values,S)||!CheckAllowedKeys(*Values,{TEXT("cp"),TEXT("sp"),TEXT("ep"),TEXT("gp"),TEXT("pp")},P,S)) { return false; }
  static const TCHAR* Keys[]={TEXT("cp"),TEXT("sp"),TEXT("ep"),TEXT("gp"),TEXT("pp")};
  for (int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
  {
   if (const auto VAmount=FindExactField(*Values,Keys[I]))
   {
    auto& Currency=Out.AddDefaulted_GetRef();
    Currency.Coin=static_cast<EDnd5eLootCoin>(I+1);
    if (!Amount(VAmount,AppendPointer(P,Keys[I]),Currency.Amount,S)) { return false; }
   }
  }
  return !Out.IsEmpty()||Invalid(P,S,TEXT("Empty coin declaration."));
 }

 static bool Range(const FJsonObject& O,const FString& At,int32& First,int32& Last,FReadState& S,bool bSingle=false)
 {
  FString Literal;
  if (!ReadRequiredInteger(O,TEXT("min"),At,1,100000,First,Literal,S)) { return false; }
  if (bSingle&&!FindExactField(O,TEXT("max"))) { Last=First;return true; }
  return ReadRequiredInteger(O,TEXT("max"),At,First,100000,Last,Literal,S);
 }

 static bool ReadCode(const FJsonObject& O,const FString& At,Kind K,FString& Out,FReadState& S)
 {
  if (K==Kind::MagicItems) { return Text(O,TEXT("type"),At,Out,S); }
  int32 Price;
  return ReadRequiredInteger(O,TEXT("type"),At,1,MAX_int32,Price,Out,S);
 }

 static bool ReadGrant(const Value& V,const FString& At,Kind K,FDnd5eLootGrant& G,FReadState& S)
 {
  JsonObject O;
  G.Kind=K;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("type"),TEXT("amount"),TEXT("typeTable")},At,S)||
      !Amount(FindExactField(*O,TEXT("amount")),AppendPointer(At,TEXT("amount")),G.Amount,S)) { return false; }
  const auto Options=FindExactField(*O,TEXT("typeTable"));
  const bool bCode=FindExactField(*O,TEXT("type")).IsValid();
  if (K==Kind::DragonMundaneItems)
  { return (!Options&&!bCode)||Invalid(At,S,TEXT("Mundane dragon rewards use a single shared table.")); }
  if (bCode==Options.IsValid()) { return Invalid(At,S,TEXT("Expected either a table type or an ordered type table.")); }
  if (bCode) { return ReadCode(*O,At,K,G.TableCode,S); }
  int32 Next=1;
  if (!Each(Options,AppendPointer(At,TEXT("typeTable")),S,[&](const Value& VOption,const FString& P)
  {
   JsonObject Option;
   auto& T=G.TypeTable.AddDefaulted_GetRef();
   if (!RequireObject(VOption,P,Option,S)||!CheckAllowedKeys(*Option,{TEXT("min"),TEXT("max"),TEXT("type"),TEXT("typeAltChoose")},P,S)||
       !Range(*Option,P,T.Minimum,T.Maximum,S)||!ReadCode(*Option,P,K,T.Code,S)) { return false; }
   if (T.Minimum!=Next||T.Maximum>100) { return Invalid(P,S,TEXT("Expected consecutive percentile bands.")); }
   Next=T.Maximum+1;
   const auto Alt=FindExactField(*Option,TEXT("typeAltChoose"));
   if (!Alt) { return true; }
   JsonObject Filter;
   const FString Key=AppendPointer(P,TEXT("typeAltChoose"));
   return RequireObject(Alt,Key,Filter,S)&&CheckAllowedKeys(*Filter,{TEXT("rarity"),TEXT("tier")},Key,S)&&
    Text(*Filter,TEXT("rarity"),Key,T.Rarity,S)&&Text(*Filter,TEXT("tier"),Key,T.Tier,S);
  })) { return false; }
  return Next==101||Invalid(At,S,TEXT("Expected complete type ranges through 100."));
 }

 static bool Grants(const FJsonObject& O,const FString& At,TArray<FDnd5eLootGrant>& Out,FReadState& S)
 {
  for (const TCHAR* Key:{TEXT("dragonMundaneItems"),TEXT("gems"),TEXT("artObjects")})
  {
   const auto V=FindExactField(O,Key);
   if (!V) { continue; }
   const Kind K=FCString::Strcmp(Key,TEXT("dragonMundaneItems"))==0?Kind::DragonMundaneItems:
    FCString::Strcmp(Key,TEXT("gems"))==0?Kind::Gems:Kind::ArtObjects;
   if (!ReadGrant(V,AppendPointer(At,Key),K,Out.AddDefaulted_GetRef(),S)) { return false; }
  }
  const auto Magic=FindExactField(O,TEXT("magicItems"));
  return !Magic||Each(Magic,AppendPointer(At,TEXT("magicItems")),S,[&](const Value& V,const FString& P)
  { return ReadGrant(V,P,Kind::MagicItems,Out.AddDefaulted_GetRef(),S); });
 }

 static bool ReadChoice(const Value& V,const FString& At,FDnd5eLootChoice& Choice,FReadState& S)
 {
  JsonObject O;
  if (!RequireObject(V,At,O,S)) { return false; }
  const auto Keys=GrantValues::Keys(*O);
  if (Keys.Num()!=1) { return Invalid(At,S,TEXT("Expected one item choice mode.")); }
  const auto& Key=Keys[0];
  const auto Items=FindExactField(*O,*Key);
  const FString P=AppendPointer(At,Key);
  using Mode=EDnd5eLootChoiceKind;
  if (Key==TEXT("fromMatching"))
  {
   Choice.Kind=Mode::Matching;
   JsonObject Filter;
   return RequireObject(Items,P,Filter,S)&&CheckAllowedKeys(*Filter,{TEXT("rarity")},P,S)&&Text(*Filter,TEXT("rarity"),P,Choice.Rarity,S);
  }
  if (Key==TEXT("fromItems")) { Choice.Kind=Mode::Items; }
  else if (Key==TEXT("fromGeneric")) { Choice.Kind=Mode::Generic; }
  else if (Key==TEXT("fromGroup")) { Choice.Kind=Mode::Group; }
  else { return Invalid(P,S,TEXT("Unknown item choice.")); }
  return Each(Items,P,S,[&](const Value& U,const FString& Path)
  {
   FString Uid,Display;
   if (!GrantValues::Text(U,Path,Uid,S)) { return false; }
   TArray<FString> Parts;
   Uid.ParseIntoArray(Parts,TEXT("|"),false);
   if (Parts.Num()>2||!TryReadRecordSelector(TEXT("item"),Parts,Choice.Items.AddDefaulted_GetRef(),Display))
   { return Invalid(Path,S,TEXT("Expected an item name and optional publication.")); }
   return true;
  });
 }

 static bool ReadEntry(const FJsonObject& O,const FString& At,FDnd5eLootEntry& E,FReadState& S,bool bNested)
 {
  if (bNested&&!CheckAllowedKeys(O,{TEXT("min"),TEXT("max"),TEXT("item"),TEXT("choose"),TEXT("spellLevel")},At,S)) { return false; }
  if (!Range(O,At,E.Minimum,E.Maximum,S,bNested)) { return false; }
  E.Metadata=MakeContentMetadata(At,S);
  if (FindExactField(O,TEXT("item")))
  {
   FString Label;
   if (!Text(O,TEXT("item"),At,Label,S)||!ReadInlines(Label,AppendPointer(At,TEXT("item")),E.Label,S)) { return false; }
  }
  if (const auto Choice=FindExactField(O,TEXT("choose")))
  { if (!ReadChoice(Choice,AppendPointer(At,TEXT("choose")),E.Choice,S)) { return false; } }
  FString Literal;
  return !FindExactField(O,TEXT("spellLevel"))||ReadRequiredInteger(O,TEXT("spellLevel"),At,0,9,E.SpellLevel,Literal,S);
 }

 static bool ReadRows(const FJsonObject& O,const FString& At,FDnd5eLootRecord& R,FReadState& S)
 {
  const FString Root=R.Kind==Kind::DragonMundaneItems?At:AppendPointer(At,TEXT("table"));
  int32 Next=1;
  if (!Each(FindExactField(O,TEXT("table")),Root,S,[&](const Value& V,const FString& P)
  {
   auto& Row=R.Rows.AddDefaulted_GetRef();
   auto& E=Row.Result;
   if (R.Kind==Kind::Gems||R.Kind==Kind::ArtObjects)
   {
    FString Description;
    E.Minimum=Next;
    E.Maximum=Next++;
    E.Metadata=MakeContentMetadata(P,S);
    return GrantValues::Text(V,P,Description,S)&&ReadInlines(Description,P,E.Label,S);
   }
   JsonObject Item;
   if (!RequireObject(V,P,Item,S)) { return false; }
   if (R.Kind==Kind::Individual)
   {
    if (!CheckAllowedKeys(*Item,{TEXT("min"),TEXT("max"),TEXT("coins")},P,S)||!Coins(*Item,P,Row.Coins,S)) { return false; }
    if (Row.Coins.IsEmpty()) { return Invalid(P,S,TEXT("Individual row needs coins.")); }
   }
   else if (R.Kind==Kind::Hoard)
   {
    if (!CheckAllowedKeys(*Item,{TEXT("min"),TEXT("max"),TEXT("gems"),TEXT("artObjects"),TEXT("magicItems")},P,S)||
        !Grants(*Item,P,Row.Grants,S)) { return false; }
   }
   else if (!CheckAllowedKeys(*Item,{TEXT("min"),TEXT("max"),TEXT("item"),TEXT("spellLevel"),TEXT("choose"),TEXT("table")},P,S)) { return false; }
   if (!ReadEntry(*Item,P,E,S,false)) { return false; }
   if (E.Minimum!=Next||E.Maximum>100) { return Invalid(P,S,TEXT("Expected contiguous percentile bands starting at one.")); }
   Next=E.Maximum+1;
   if (const auto Inner=FindExactField(*Item,TEXT("table")))
   {
    if (R.Kind!=Kind::MagicItems) { return Invalid(P,S,TEXT("Unexpected nested rolls.")); }
    int32 Child=1;
    if (!Each(Inner,AppendPointer(P,TEXT("table")),S,[&](const Value& VChild,const FString& Pointer)
    {
     JsonObject Sub;
     auto& Option=Row.Subtable.AddDefaulted_GetRef();
     if (!RequireObject(VChild,Pointer,Sub,S)||!ReadEntry(*Sub,Pointer,Option,S,true)) { return false; }
     if (Option.Minimum!=Child) { return Invalid(Pointer,S,TEXT("Expected consecutive subtable results.")); }
     Child=Option.Maximum+1;
     return true;
    })) { return false; }
   }
   return true;
  })) { return false; }
  return R.Kind==Kind::Gems||R.Kind==Kind::ArtObjects||Next==101||Invalid(Root,S,TEXT("Percentile table must reach 100."));
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eLootRecord& R,FReadState& S)
 {
  R.Header.DisplayName=R.Identity.Name;
  R.SourceRecordJson=R.Header.Provenance[0].AdditionalMetadataJson;
  R.Kind=Dnd5e::Loot::KindOf(R.Identity.Category);
  FString Literal;
  if (R.Kind==Kind::Individual||R.Kind==Kind::Hoard)
  {
   if (!ReadRequiredInteger(O,TEXT("crMin"),At,0,30,R.CrMin,Literal,S)||
       !ReadRequiredInteger(O,TEXT("crMax"),At,R.CrMin,30,R.CrMax,Literal,S)) { return false; }
  }
  if (R.Kind==Kind::Gems||R.Kind==Kind::ArtObjects)
  {
   if (!ReadRequiredInteger(O,TEXT("type"),At,1,MAX_int32,R.ValueGp,Literal,S)) { return false; }
  }
  if (R.Kind==Kind::MagicItems&&!Text(O,TEXT("type"),At,R.TableCode,S)) { return false; }
  if (R.Kind==Kind::Dragon||R.Kind==Kind::Hoard)
  {
   if (!Coins(O,At,R.BaseCoins,S)) { return false; }
   if (R.BaseCoins.IsEmpty()) { return Invalid(At,S,TEXT("Expected base currency.")); }
  }
  if (R.Kind==Kind::Dragon)
  {
   if (!Grants(O,At,R.BaseGrants,S)) { return false; }
   if (R.BaseGrants.IsEmpty()) { return Invalid(At,S,TEXT("Expected dragon treasure.")); }
  }
  else if (!ReadRows(O,At,R,S)) { return false; }

  if (const auto Reprints=FindExactField(O,TEXT("reprintedAs")))
  {
   if (!Each(Reprints,AppendPointer(At,TEXT("reprintedAs")),S,[&](const Value& V,const FString& P)
   {
    FString Uid;
    if (!GrantValues::Text(V,P,Uid,S)) { return false; }
    FString Name,Source;
    if (!Uid.Split(TEXT("|"),&Name,&Source)||Source.Contains(TEXT("|"))) { return Invalid(P,S,TEXT("Expected a qualified reprint.")); }
    auto& Link=R.Reprints.AddDefaulted_GetRef();
    Link.Category=R.Identity.Category;
    Link.Name=Name.TrimStartAndEnd();
    Link.bHasSource=true;
    Link.SourceId=Source.TrimStartAndEnd();
    FDnd5eRecordId Target;
    return (Dnd5e::Loot::TryMakeId(R.Header.RecordId.DatasetNamespace,Link,Target)&&Target!=R.Header.RecordId)||
     Invalid(P,S,TEXT("Expected a different publication identity."));
   })) { return false; }
  }
  if (R.Kind==Kind::DragonMundaneItems) { return true; }
  if (R.Kind==Kind::Individual) { return CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("crMin"),TEXT("crMax"),TEXT("table")},At,S); }
  if (R.Kind==Kind::Hoard) { return CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("crMin"),TEXT("crMax"),TEXT("coins"),TEXT("table")},At,S); }
  if (R.Kind==Kind::Dragon)
  { return CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("coins"),TEXT("dragonMundaneItems"),TEXT("gems"),TEXT("artObjects"),TEXT("magicItems")},At,S); }
  return CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("type"),TEXT("table"),TEXT("reprintedAs")},At,S);
 }
}

FDnd5eJsonLootReadResult FDnd5eJsonLootReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonLootReadResult Result;
 Result.Status=EDnd5eJsonReadStatus::Failure;
 TMap<FDnd5eRecordId,Publications::FSupplement> Unused;
 TArray<FDnd5eLootRecord> Records;
 if (!Publications::ReadRows(Documents,{
  {TEXT("individual"),nullptr,Dnd5e::Loot::Individual},
  {TEXT("hoard"),nullptr,Dnd5e::Loot::Hoard},
  {TEXT("dragon"),nullptr,Dnd5e::Loot::Dragon},
  {TEXT("gems"),nullptr,Dnd5e::Loot::Gems},
  {TEXT("artObjects"),nullptr,Dnd5e::Loot::ArtObjects},
  {TEXT("magicItems"),nullptr,Dnd5e::Loot::MagicItems},
  {TEXT("dragonMundaneItems"),nullptr,Dnd5e::Loot::DragonMundaneItems,TEXT("Dragon Mundane Items"),TEXT("loot.json")}},
  TEXT("Dnd5e.Loot.InvalidInput"),Dnd5e::Loot::TryMakeId,Dnd5eJsonReader::Loot::ReadPrimary,Records,Unused,Result.Diagnostics)) { return Result; }
 FDnd5eLootCatalog Validation;
 TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);
 Result.Status=EDnd5eJsonReadStatus::Success;
 return Result;
}
