// Developed by Neko Creative Technologies
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::GrantValues;
 bool SpellUid(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eGrantedSpell& Out,FReadState& S)
 {
  if (!Text(V,At,Out.SourceUid,S)||!Metadata(V,At,Out.Metadata,S)) { return false; }
  TArray<FString> Hash;Out.SourceUid.ParseIntoArray(Hash,TEXT("#"),false);
  if (Hash.IsEmpty()||Hash.Num()>2) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Malformed granted-spell UID.")); }
  if (Hash.Num()==2)
  {
   Out.bHasCastLevel=true;
   if (Hash[1]==TEXT("c")) { Out.CastLevel=0; }
   else if (!TryParseBoundedIntegerToken(Hash[1],0,9,Out.CastLevel)||FString::FromInt(Out.CastLevel)!=Hash[1]) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid explicit spell cast level.")); }
  }
  TArray<FString> Parts;Hash[0].ParseIntoArray(Parts,TEXT("|"),false);
  if (Parts.IsEmpty()||Parts.Num()>2||!ValidateIdentityText(Parts[0],At,S)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected a spell name with optional publication.")); }
  Out.Selector.Category=Dnd5e::Category::Spell;Out.Selector.Name=Parts[0];Out.Selector.bHasSource=Parts.Num()==2&&!Parts[1].IsEmpty();
  if (Out.Selector.bHasSource) { if (!ValidateIdentityText(Parts[1],At,S)) { return false; } Out.Selector.SourceId=Parts[1]; } return true;
 }
 bool Selection(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eSpellGrant& G,FReadState& S)
 {
  if (!Metadata(V,At,G.Metadata,S)) { return false; }
  if (V->Type==EJson::String)
  { G.Selection=EDnd5eSpellGrantSelection::Specific;FDnd5eGrantedSpell Spell;if (!SpellUid(V,At,Spell,S)) { return false; } G.Spells.Add(MoveTemp(Spell));return true; }
  TSharedPtr<FJsonObject> O;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("choose"),TEXT("all"),TEXT("count")},At,S)) { return false; }
  const auto All=FindExactField(*O,TEXT("all")),Choose=FindExactField(*O,TEXT("choose")),Count=FindExactField(*O,TEXT("count"));
  if (All.IsValid()==Choose.IsValid()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Declare exactly one spell choice or all-matches filter.")); }
  if (All)
  {
   if (All->Type!=EJson::String||Count) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("All-matches expects a filter string and no count.")); }
   G.Selection=EDnd5eSpellGrantSelection::All;G.bHasFilter=true;G.Filter=All->AsString();G.Count=0;return true;
  }
  G.Selection=EDnd5eSpellGrantSelection::Choose;
  if (Choose->Type==EJson::String)
  { G.bHasFilter=true;G.Filter=Choose->AsString();if (Count&&!Int(Count,AppendPointer(At,TEXT("count")),1,MAX_int32,G.Count,S)) { return false; } return true; }
  TSharedPtr<FJsonObject> From;
  if (Count||!RequireObject(Choose,AppendPointer(At,TEXT("choose")),From,S)||!CheckAllowedKeys(*From,{TEXT("from"),TEXT("count")},AppendPointer(At,TEXT("choose")),S)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("A list choice stores its count inside choose.")); }
  const FString P=AppendPointer(At,TEXT("choose"));const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!RequireArray(FindExactField(*From,TEXT("from")),AppendPointer(P,TEXT("from")),Items,S)) { return false; }
  if (Items->IsEmpty()||Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Expected 1 to 1024 spell options.")); }
  if (const auto N=FindExactField(*From,TEXT("count"))) { if (!Int(N,AppendPointer(P,TEXT("count")),1,Items->Num(),G.Count,S)) { return false; } }
  TSet<FString> Seen;
  for (int32 I=0;I<Items->Num();++I)
  {
   FDnd5eGrantedSpell Spell;if (!SpellUid((*Items)[I],AppendPointer(AppendPointer(P,TEXT("from")),FString::FromInt(I)),Spell,S)) { return false; }
   if (Seen.Contains(Spell.SourceUid)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Duplicate explicit spell choice.")); } Seen.Add(Spell.SourceUid);G.Spells.Add(MoveTemp(Spell));
  } return true;
 }
 bool SpellList(const TSharedPtr<FJsonValue>& V,const FString& At,const FDnd5eSpellGrant& Prototype,TArray<FDnd5eSpellGrant>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(V,At,A,S)) { return false; }
  if (A->Num()>4096||Out.Num()+A->Num()>65536) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Spell grant limit exceeded.")); }
  for (int32 I=0;I<A->Num();++I)
  { FDnd5eSpellGrant G=Prototype;if (!Selection((*A)[I],AppendPointer(At,FString::FromInt(I)),G,S)) { return false; } Out.Add(MoveTemp(G)); } return true;
 }
 bool UsageCount(const FString& Key,const FString& At,FDnd5eSpellGrantUsage& U,FReadState& S)
 {
  FString CountKey=Key;U.bEach=CountKey.EndsWith(TEXT("e"),ESearchCase::CaseSensitive);if (U.bEach) { CountKey.LeftChopInline(1); }
  if (CountKey==TEXT("pb")) { U.bUseProficiencyBonus=true;return true; }
  U.CountAbility=Ability(CountKey);
  if (U.CountAbility.IsValid()) { return true; }
  U.bHasCount=true;
  if (!TryParseBoundedIntegerToken(CountKey,1,MAX_int32,U.Count)||FString::FromInt(U.Count)!=CountKey) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Usage count must be a positive integer or an ability modifier key.")); } return true;
 }
 bool LevelSpells(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eSpellGrant G,TArray<FDnd5eSpellGrant>& Out,FReadState& S)
 {
  G.Usage.GroupKey=At;if (!Metadata(V,At,G.Usage.Metadata,S)) { return false; }
  if (V->Type==EJson::Array) { return SpellList(V,At,G,Out,S); }
  TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)) { return false; }
  for (const auto& K:Keys(*O))
  {
   FDnd5eSpellGrant Proto=G;const FString P=AppendPointer(At,K);const auto Entry=FindExactField(*O,*K);Proto.Usage={};Proto.Usage.GroupKey=P;
   if (K==TEXT("_")||K==TEXT("will")||K==TEXT("ritual"))
   {
    Proto.Usage.Kind=K==TEXT("will")?EDnd5eSpellGrantUsageKind::AtWill:K==TEXT("ritual")?EDnd5eSpellGrantUsageKind::Ritual:EDnd5eSpellGrantUsageKind::Unspecified;
    if (!Metadata(Entry,P,Proto.Usage.Metadata,S)||!SpellList(Entry,P,Proto,Out,S)) { return false; } continue;
   }
   Proto.Usage.Kind=K==TEXT("daily")?EDnd5eSpellGrantUsageKind::Daily:K==TEXT("rest")?EDnd5eSpellGrantUsageKind::Rest:
    K==TEXT("resource")?EDnd5eSpellGrantUsageKind::Resource:K==TEXT("limited")?EDnd5eSpellGrantUsageKind::Limited:EDnd5eSpellGrantUsageKind::Unspecified;
   if (Proto.Usage.Kind==EDnd5eSpellGrantUsageKind::Unspecified) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported spell grant usage kind.")); }
   TSharedPtr<FJsonObject> Counts;if (!RequireObject(Entry,P,Counts,S)) { return false; }
   for (const auto& Count:Keys(*Counts))
   {
    FDnd5eSpellGrant Limited=Proto;const FString Q=AppendPointer(P,Count);Limited.Usage.GroupKey=Q;
    if (!UsageCount(Count,Q,Limited.Usage,S)||!Metadata(FindExactField(*Counts,*Count),Q,Limited.Usage.Metadata,S)||!SpellList(FindExactField(*Counts,*Count),Q,Limited,Out,S)) { return false; }
   }
  } return true;
 }
}
namespace Dnd5eJsonReader
{
 using namespace GrantValues;
 bool ReadAdditionalSpells(const TSharedPtr<FJsonValue>& Value,const FString& At,TArray<FDnd5eSpellGrantSet>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(Value,At,A,S)) { return false; }
  if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Too many additional-spell blocks.")); }
  for (int32 I=0;I<A->Num();++I)
  {
   const FString P=AppendPointer(At,FString::FromInt(I));TSharedPtr<FJsonObject> O;FDnd5eSpellGrantSet Set;
   if (!RequireObject((*A)[I],P,O,S)||!CheckAllowedKeys(*O,{TEXT("name"),TEXT("ability"),TEXT("resourceName"),TEXT("known"),TEXT("innate"),TEXT("prepared"),TEXT("expanded")},P,S)||!Metadata((*A)[I],P,Set.Metadata,S)) { return false; }
   if (FindExactField(*O,TEXT("name"))&&!ReadRequiredString(*O,TEXT("name"),P,Set.Name,S)) { return false; }
   if (FindExactField(*O,TEXT("resourceName"))&&!ReadRequiredString(*O,TEXT("resourceName"),P,Set.ResourceName,S)) { return false; }
   if (const auto Ab=FindExactField(*O,TEXT("ability")))
   {
    const FString AbilityAt=AppendPointer(P,TEXT("ability"));
    if (Ab->Type==EJson::Object)
    {
     const auto OAb=Ab->AsObject();const TArray<TSharedPtr<FJsonValue>>* Choices=nullptr;if (!CheckAllowedKeys(*OAb,{TEXT("choose")},AbilityAt,S)||!RequireArray(FindExactField(*OAb,TEXT("choose")),AppendPointer(AbilityAt,TEXT("choose")),Choices,S)||Choices->IsEmpty()||Choices->Num()>6) { return false; }
     for (const auto& V:*Choices) { FString Key;if (!Text(V,AbilityAt,Key,S)) { return false; }const auto Tag=Ability(Key);if (!Tag.IsValid()||Set.AbilityChoices.HasTagExact(Tag)) { return Fail(S,Codes::InvalidFieldValue,AbilityAt,TEXT("Invalid spellcasting ability choice.")); }Set.AbilityChoices.AddTag(Tag); }
    }
    else
    {
     FString Key;if (!Text(Ab,AbilityAt,Key,S)) { return false; }if (Key==TEXT("inherit")) { Set.bInheritAbility=true; }
     else { Set.Ability=Ability(Key);if (!Set.Ability.IsValid()) { return Fail(S,Codes::UnsupportedRequiredValue,AbilityAt,TEXT("Unknown explicit grant ability.")); } }
    }
   }
   const struct { const TCHAR* Key;EDnd5eSpellGrantMode Mode; } Modes[]={{TEXT("known"),EDnd5eSpellGrantMode::Known},{TEXT("innate"),EDnd5eSpellGrantMode::Innate},{TEXT("prepared"),EDnd5eSpellGrantMode::Prepared},{TEXT("expanded"),EDnd5eSpellGrantMode::Expanded}};
   for (const auto& M:Modes)
   {
    const auto V=FindExactField(*O,M.Key);if (!V) { continue; } const FString Q=AppendPointer(P,M.Key);TSharedPtr<FJsonObject> Levels;
    if (!RequireObject(V,Q,Levels,S)) { return false; }
    for (const auto& K:Keys(*Levels))
    {
     FDnd5eSpellGrant G;G.Mode=M.Mode;
     if (K!=TEXT("_"))
     {
      const bool Slot=K.StartsWith(TEXT("s"),ESearchCase::CaseSensitive);const FString N=Slot?K.Mid(1):K;
      if (!TryParseBoundedIntegerToken(N,Slot?0:1,Slot?9:20,G.Level)||FString::FromInt(G.Level)!=N) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Q,K),TEXT("Invalid spell grant unlock level.")); }
      G.Unlock=Slot?EDnd5eSpellGrantUnlock::SpellLevel:EDnd5eSpellGrantUnlock::Level;
     }
     if (!LevelSpells(FindExactField(*Levels,*K),AppendPointer(Q,K),G,Set.Grants,S)) { return false; }
    }
   }
   Out.Add(MoveTemp(Set));
  } return true;
 }
 bool ReadFixedSpellProgression(const TSharedPtr<FJsonValue>& Value,const FString& At,TArray<FDnd5eFixedSpellProgression>& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;if (!RequireObject(Value,At,O,S)) { return false; }
  for (const auto& K:Keys(*O))
  {
   int32 Level=0;const FString P=AppendPointer(At,K);
   if (!TryParseBoundedIntegerToken(K,1,20,Level)||FString::FromInt(Level)!=K) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid fixed-spell progression level.")); }
   TSharedPtr<FJsonObject> Counts;if (!RequireObject(FindExactField(*O,*K),P,Counts,S)) { return false; }
   for (const auto& SpellLevel:Keys(*Counts))
   {
    FDnd5eFixedSpellProgression Entry;Entry.Level=Level;const FString Q=AppendPointer(P,SpellLevel);
    if (!TryParseBoundedIntegerToken(SpellLevel,0,9,Entry.SpellLevel)||FString::FromInt(Entry.SpellLevel)!=SpellLevel) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Invalid fixed spell level.")); }
    if (!Int(FindExactField(*Counts,*SpellLevel),Q,0,MAX_int32,Entry.Count,S)||!Metadata(FindExactField(*Counts,*SpellLevel),Q,Entry.Metadata,S)) { return false; } Out.Add(MoveTemp(Entry));
   }
  }
  Out.Sort([](const auto& A,const auto& B){return A.Level!=B.Level?A.Level<B.Level:A.SpellLevel<B.SpellLevel;});return true;
 }
}
