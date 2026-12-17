// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Origins/Dnd5eOriginRecord.h"

namespace Dnd5eJsonReader
{
 inline bool ReadSpeeds(const FJsonObject& O,const FString& At,TArray<FDnd5eOriginSpeed>& Out,FReadState& S)
 {
  if (const auto V=FindExactField(O,TEXT("speed")))
  {
   const FString P=AppendPointer(At,TEXT("speed"));
   auto AddSpeed=[&](const FString& Mode,const TSharedPtr<FJsonValue>& Value,const FString& Path)
   {
    auto& Speed=Out.AddDefaulted_GetRef();Speed.Mode=Mode;
    if (Value->Type==EJson::Boolean&&Value->AsBool()&&Mode!=TEXT("walk")) { Speed.bEqualsWalk=true;return true; }
    Speed.Distance.Unit=EDnd5eDistanceUnit::Feet;return ReadNonnegativeNumber(Value,Path,Speed.Distance.Amount,S);
   };
   if (V->Type==EJson::Object)
   {
    const auto M=V->AsObject();
    if (M->Values.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a movement mode.")); }
    if (!CheckAllowedKeys(*M,{TEXT("walk"),TEXT("fly"),TEXT("swim"),TEXT("climb"),TEXT("burrow")},P,S)) { return false; }
    for (const TCHAR* Mode:{TEXT("walk"),TEXT("fly"),TEXT("swim"),TEXT("climb"),TEXT("burrow")})
    { if (const auto X=FindExactField(*M,Mode)) { if (!AddSpeed(Mode,X,AppendPointer(P,Mode))) { return false; } } }
   }
   else if (!AddSpeed(TEXT("walk"),V,P)) { return false; }
  }
  return true;
 }
}
