#include "Readers/Grants/Dnd5eJsonDeclarationModifiers.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"
namespace Dnd5eJsonReader
{
 bool ApplyDeclarationArrayOperation(FJsonObject& Target,const FString& Field,const TSharedPtr<FJsonValue>& Value,const FString& At,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;FString Mode;if (!RequireObject(Value,At,O,S)||!ReadRequiredString(*O,TEXT("mode"),At,Mode,S)) { return false; }
  if ((Field!=TEXT("entries")&&Field!=TEXT("images"))||!CheckAllowedKeys(*O,{TEXT("mode"),TEXT("replace"),TEXT("items"),TEXT("names"),TEXT("index")},At,S)) { return Fail(S,Codes::UnsupportedRequiredValue,At,TEXT("Unsupported copy array field.")); }
  if (!FindExactField(Target,*Field)&&(Mode==TEXT("appendArr")||Mode==TEXT("prependArr"))) { Target.SetArrayField(Field,TArray<TSharedPtr<FJsonValue>>{}); }
  const auto V=FindExactField(Target,*Field);if (!V||V->Type!=EJson::Array) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Missing array modifier target.")); }auto A=V->AsArray();
  const auto Name=[](const TSharedPtr<FJsonValue>& X) { FString N;if (X->Type==EJson::Object) { X->AsObject()->TryGetStringField(TEXT("name"),N); }return N; };
  if (Mode==TEXT("removeArr"))
  {
   const auto NameList=FindExactField(*O,TEXT("names"));if (!NameList) { return Fail(S,Codes::MissingRequiredField,At,TEXT("Named removal requires names.")); }
   const auto Names=NameList->Type==EJson::Array?NameList->AsArray():TArray<TSharedPtr<FJsonValue>>{NameList};
   for (const auto& N:Names)
   { if (N->Type!=EJson::String||N->AsString().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected named removals.")); }const int32 Count=A.RemoveAll([&](const auto& X){return Name(X)==N->AsString();});if (Count!=1) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Named removal must identify one array member.")); } }
  }
  else if (Mode==TEXT("replaceArr")||Mode==TEXT("appendArr")||Mode==TEXT("prependArr")||Mode==TEXT("insertArr"))
  {
   const auto Items=FindExactField(*O,TEXT("items"));if (!Items) { return Fail(S,Codes::MissingRequiredField,At,TEXT("Array operation needs items.")); }
   const auto New=Items->Type==EJson::Array?Items->AsArray():TArray<TSharedPtr<FJsonValue>>{Items};int32 Index=Mode==TEXT("prependArr")?0:A.Num();
   if (Mode==TEXT("insertArr")&&!GrantValues::Int(FindExactField(*O,TEXT("index")),At,0,A.Num(),Index,S)) { return false; }
   if (Mode==TEXT("replaceArr"))
   {
    const auto Replace=FindExactField(*O,TEXT("replace"));Index=INDEX_NONE;
    if (Replace&&Replace->Type==EJson::String)
    { for (int32 I=0;I<A.Num();++I) { if (Name(A[I])==Replace->AsString()) { if (Index!=INDEX_NONE) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Ambiguous array replacement.")); }Index=I; } } }
    else if (Replace&&Replace->Type==EJson::Object) { if (!CheckAllowedKeys(*Replace->AsObject(),{TEXT("index")},At,S)||!GrantValues::Int(FindExactField(*Replace->AsObject(),TEXT("index")),At,0,A.Num()-1,Index,S)) { return false; } }
    if (!A.IsValidIndex(Index)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Array replacement target not found.")); }A.RemoveAt(Index);
   }
   if (A.Num()+New.Num()>100000) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Declaration array limit exceeded.")); }A.Insert(New,Index);
  }
  else { return Fail(S,Codes::UnsupportedRequiredValue,At,TEXT("Unsupported option array operation.")); }
  Target.SetArrayField(Field,A);return true;
 }
}
