// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace Dnd5eJsonReader::PublicationFields
{
 using Value=TSharedPtr<FJsonValue>;
 template<class F>
 bool Each(const Value& V,const FString& At,FReadState& S,F Visit)
 {
  const TArray<Value>* Items=nullptr;
  if (!RequireArray(V,At,Items,S)) { return false; }
  if (Items->IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected a nonempty array.")); }
  if (Items->Num()>10000) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Publication array limit exceeded.")); }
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
}
