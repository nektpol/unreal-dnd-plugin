// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5eJsonReader::GrantValues
{
 inline FGameplayTag Ability(const FString& Key)
 {
  const struct { const TCHAR* Key; FGameplayTag Tag; } Values[]={{TEXT("str"),Dnd5e::Ability::Strength},{TEXT("dex"),Dnd5e::Ability::Dexterity},{TEXT("con"),Dnd5e::Ability::Constitution},
   {TEXT("int"),Dnd5e::Ability::Intelligence},{TEXT("wis"),Dnd5e::Ability::Wisdom},{TEXT("cha"),Dnd5e::Ability::Charisma}};
  for (const auto& V:Values) { if (Key.Equals(V.Key,ESearchCase::CaseSensitive)) { return V.Tag; } } return {};
 }
 inline TArray<FString> Keys(const FJsonObject& O)
 { TArray<FString> Out; for (const auto& P:O.Values) { Out.Emplace(P.Key.Len(),*P.Key); } Out.Sort(); return Out; }
 inline bool Int(const TSharedPtr<FJsonValue>& V,const FString& At,int32 Min,int32 Max,int32& Out,FReadState& S)
 {
  FDnd5eNumber N;
  if (!ReadNumberValue(V,At,N,S)) { return false; }
  if (N.Kind!=EDnd5eNumberKind::Integer || N.Integer<Min || N.Integer>Max) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected a bounded whole number.")); }
  Out=N.Integer; return true;
 }
 inline bool Text(const TSharedPtr<FJsonValue>& V,const FString& At,FString& Out,FReadState& S)
 {
  if (!V || V->Type!=EJson::String || V->AsString().TrimStartAndEnd().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected nonempty declaration text.")); }
  Out=V->AsString(); return true;
 }
 inline bool Metadata(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eContentMetadata& Out,FReadState& S)
 { Out=MakeContentMetadata(At,S); return SerializeValue(V,Out.AdditionalMetadataJson,At,S); }
}
