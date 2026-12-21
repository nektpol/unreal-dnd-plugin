// Developed by Neko Creative Technologies
#pragma once
#include "Decks/Dnd5eDeckRecord.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace Dnd5eJsonReader::Decks
{
 using Value=TSharedPtr<FJsonValue>;
 using Record=FDnd5eDeckRecord;
 using Kind=EDnd5eDeckKind;
 struct FCopy
 {
  FDnd5eRecordId Parent;
  TSet<FString> Preserve;
  int32 Index=INDEX_NONE;
  FDnd5eContentBlock Replacement;
  bool bHasPage=false;
 };

 template<class F>
 bool Each(const Value& V,const FString& At,FReadState& S,F Visit)
 {
  const TArray<Value>* Items=nullptr;
  if (!RequireArray(V,At,Items,S)) { return false; }
  if (Items->IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected a nonempty array.")); }
  if (Items->Num()>10000) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Deck array limit exceeded.")); }
  for (int32 I=0;I<Items->Num();++I)
  { if (!Visit((*Items)[I],AppendPointer(At,FString::FromInt(I)))) { return false; } }
  return true;
 }

 inline bool Strings(const FJsonObject& O,const TCHAR* Key,const FString& At,TArray<FString>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,Key);
  return !V||Each(V,AppendPointer(At,Key),S,[&](const Value& Item,const FString& P)
  { return GrantValues::Text(Item,P,Out.AddDefaulted_GetRef(),S); });
 }

 inline bool Text(const FJsonObject& O,const TCHAR* Key,const FString& At,FString& Out,FReadState& S)
 { return GrantValues::Text(FindExactField(O,Key),AppendPointer(At,Key),Out,S); }

 inline bool CardUid(const FString& Uid,const FString& P,FDnd5eRecordSelector& Target,FReadState& S)
 {
  TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);FString Display;
  if (Parts.Num()<2||Parts.Num()>3||!TryReadRecordSelector(TEXT("card"),Parts,Target,Display))
  { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected card name, set and optional publication.")); }
  // 5etools card UIDs default to DMG. Ordinary inline selectors keep the source omission.
  if (!Target.bHasSource) { Target.bHasSource=true;Target.SourceId=TEXT("DMG"); }
  return true;
 }

 bool ReadSpreads(const Value& V,const FString& At,TArray<FDnd5eDeckSpread>& Out,FReadState& S);
 bool ReadCopy(const Value& V,const FString& At,FCopy& Copy,FReadState& S);
 bool ApplyCopies(TArray<Record>& Records,const TMap<FDnd5eRecordId,int32>& Ids,const TMap<int32,FCopy>& Copies,TArray<FDnd5eDiagnostic>& Issues);
}
