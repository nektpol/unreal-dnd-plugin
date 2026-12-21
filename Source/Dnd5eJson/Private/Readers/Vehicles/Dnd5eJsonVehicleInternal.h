// Developed by Neko Creative Technologies
#pragma once
#include "Vehicles/Dnd5eVehicleRecord.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace Dnd5eJsonReader::Vehicles
{
 using Record=FDnd5eVehicleRecord;
 using Kind=EDnd5eVehicleKind;
 using Value=TSharedPtr<FJsonValue>;

 template<class Function>
 bool Each(const Value& V,const FString& At,FReadState& S,Function Visit)
 {
  const TArray<Value>* Items=nullptr;
  if (!RequireArray(V,At,Items,S)) { return false; }
  if (Items->IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected a nonempty array.")); }
  if (Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Vehicle array limit exceeded.")); }
  for (int32 I=0;I<Items->Num();++I)
  { if (!Visit((*Items)[I],AppendPointer(At,FString::FromInt(I)))) { return false; } }
  return true;
 }

 inline bool OptionalInt(const FJsonObject& O,const TCHAR* Key,const FString& At,int32& Out,FReadState& S,int32 Min=0)
 {
  const auto V=FindExactField(O,Key);
  return !V||GrantValues::Int(V,AppendPointer(At,Key),Min,MAX_int32,Out,S);
 }

 inline bool Note(const FJsonObject& O,const TCHAR* Key,const FString& At,TArray<FDnd5eInlineContent>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,Key);
  if (!V) { return true; }
  const FString P=AppendPointer(At,Key);FString Text;
  return GrantValues::Text(V,P,Text,S)&&ReadInlines(Text,P,Out,S);
 }

 inline bool Price(const FJsonObject& O,const FString& At,TArray<FDnd5eMoney>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("cost"));
  if (!V) { return true; }
  auto& M=Out.AddDefaulted_GetRef();M.Currency=EDnd5eCurrency::Copper;
  return ReadNonnegativeNumber(V,AppendPointer(At,TEXT("cost")),M.Amount,S);
 }

 bool Sizes(const FJsonObject& O,const FString& At,TArray<EDnd5eSize>& Out,FReadState& S);
 bool Integrity(const FJsonObject& O,const FString& At,FDnd5eVehicleIntegrity& Out,FReadState& S,bool bPrimary);
 bool Components(const FJsonObject& O,const FString& At,Record& R,FReadState& S);
}
