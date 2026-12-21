// Developed by Neko Creative Technologies
#include "Readers/Vehicles/Dnd5eJsonVehicleInternal.h"
#include "Readers/Dnd5eJsonSize.h"

namespace Dnd5eJsonReader::Vehicles
{
 bool Sizes(const FJsonObject& O,const FString& At,TArray<EDnd5eSize>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("size"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("size"));
  auto Add=[&](const Value& Item,const FString& Path)
  {
   FString Code;if (!GrantValues::Text(Item,Path,Code,S)) { return false; }
   const auto Size=SizeFromCode(Code);
   if (Size==EDnd5eSize::Unspecified||Out.Contains(Size)) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Unknown or duplicate size.")); }
   Out.Add(Size);return true;
  };
  return V->Type==EJson::String?Add(V,P):Each(V,P,S,Add);
 }

 static bool ArmorSources(const FJsonObject& O,const TCHAR* Key,const FString& At,FDnd5eVehicleIntegrity& Out,FReadState& S)
 {
  const auto V=FindExactField(O,Key);
  return !V||Each(V,AppendPointer(At,Key),S,[&](const Value& Item,const FString& P)
  { return GrantValues::Text(Item,P,Out.ArmorSources.AddDefaulted_GetRef(),S); });
 }

 bool Integrity(const FJsonObject& O,const FString& At,FDnd5eVehicleIntegrity& Out,FReadState& S,bool bPrimary)
 {
  if (const auto V=FindExactField(O,TEXT("ac")))
  {
   const FString P=AppendPointer(At,TEXT("ac"));
   if (bPrimary&&V->Type==EJson::Array)
   {
    const TArray<Value>* Items=nullptr;TSharedPtr<FJsonObject> Armor;
    if (!RequireArray(V,P,Items,S)) { return false; }
    if (Items->Num()!=1) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected one vehicle armor value.")); }
    const FString Path=AppendPointer(P,TEXT("0"));
    if (!RequireObject((*Items)[0],Path,Armor,S)||!CheckAllowedKeys(*Armor,{TEXT("ac"),TEXT("from")},Path,S)||
        !GrantValues::Int(FindExactField(*Armor,TEXT("ac")),AppendPointer(Path,TEXT("ac")),0,MAX_int32,Out.ArmorClass,S)||
        !ArmorSources(*Armor,TEXT("from"),Path,Out,S)) { return false; }
   }
   else if (!GrantValues::Int(V,P,0,MAX_int32,Out.ArmorClass,S)) { return false; }
  }
  if (!bPrimary&&(!ArmorSources(O,TEXT("acFrom"),At,Out,S)||!OptionalInt(O,TEXT("dt"),At,Out.DamageThreshold,S))) { return false; }
  const auto Hp=FindExactField(O,TEXT("hp"));if (!Hp) { return true; }
  const FString P=AppendPointer(At,TEXT("hp"));
  if (!bPrimary||Hp->Type!=EJson::Object) { return GrantValues::Int(Hp,P,0,MAX_int32,Out.HitPoints,S); }
  TSharedPtr<FJsonObject> Stats;if (!RequireObject(Hp,P,Stats,S)) { return false; }
  if (FindExactField(*Stats,TEXT("average")))
  {
   Out.HitPointFormula.Syntax=TEXT("5etools");
   return CheckAllowedKeys(*Stats,{TEXT("average"),TEXT("formula")},P,S)&&
    GrantValues::Int(FindExactField(*Stats,TEXT("average")),AppendPointer(P,TEXT("average")),0,MAX_int32,Out.HitPoints,S)&&
    GrantValues::Text(FindExactField(*Stats,TEXT("formula")),AppendPointer(P,TEXT("formula")),Out.HitPointFormula.Expression,S);
  }
  return CheckAllowedKeys(*Stats,{TEXT("hp"),TEXT("dt"),TEXT("mt")},P,S)&&
   GrantValues::Int(FindExactField(*Stats,TEXT("hp")),AppendPointer(P,TEXT("hp")),0,MAX_int32,Out.HitPoints,S)&&
   OptionalInt(*Stats,TEXT("dt"),P,Out.DamageThreshold,S)&&OptionalInt(*Stats,TEXT("mt"),P,Out.MishapThreshold,S);
 }

 static bool Component(const FJsonObject& O,const FString& At,FDnd5eVehicleComponent& C,FReadState& S)
 {
  if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("count"),TEXT("crew"),TEXT("size"),TEXT("ac"),TEXT("hp"),TEXT("dt"),TEXT("isControl"),
      TEXT("hpNote"),TEXT("speed"),TEXT("costs"),TEXT("entries"),TEXT("action")},At,S)) { return false; }
  FString Name;const FString P=AppendPointer(At,TEXT("name"));
  if (!GrantValues::Text(FindExactField(O,TEXT("name")),P,Name,S)||!ReadInlines(Name,P,C.Name,S)||
      !OptionalInt(O,TEXT("count"),At,C.Count,S,1)||!OptionalInt(O,TEXT("crew"),At,C.Crew,S)||
      !Sizes(O,At,C.Sizes,S)||!Integrity(O,At,C.Integrity,S,false)||!Note(O,TEXT("hpNote"),At,C.HitPointNote,S)||
      !ReadOptionalBool(O,TEXT("isControl"),At,C.bIsControl,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("speed")))
  {
   if (!Each(V,AppendPointer(At,TEXT("speed")),S,[&](const Value& Item,const FString& Path)
   {
    TSharedPtr<FJsonObject> Speed;auto& Row=C.Speeds.AddDefaulted_GetRef();
    return RequireObject(Item,Path,Speed,S)&&CheckAllowedKeys(*Speed,{TEXT("mode"),TEXT("entries")},Path,S)&&
     GrantValues::Text(FindExactField(*Speed,TEXT("mode")),AppendPointer(Path,TEXT("mode")),Row.Mode,S)&&
     ReadBlocks(FindExactField(*Speed,TEXT("entries")),AppendPointer(Path,TEXT("entries")),Row.Description,S);
   })) { return false; }
  }
  if (const auto V=FindExactField(O,TEXT("costs")))
  {
   if (!Each(V,AppendPointer(At,TEXT("costs")),S,[&](const Value& Item,const FString& Path)
   {
    TSharedPtr<FJsonObject> Cost;auto& Row=C.Costs.AddDefaulted_GetRef();
    if (!RequireObject(Item,Path,Cost,S)||!CheckAllowedKeys(*Cost,{TEXT("note"),TEXT("cost")},Path,S)||
        !Price(*Cost,Path,Row.Cost,S)||!Note(*Cost,TEXT("note"),Path,Row.Note,S)) { return false; }
    return !Row.Note.IsEmpty()||!Row.Cost.IsEmpty()||Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected a price or a note."));
   })) { return false; }
  }
  const auto Entries=FindExactField(O,TEXT("entries")),Actions=FindExactField(O,TEXT("action"));
  return (!Entries||ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),C.Description,S))&&
   (!Actions||ReadBlocks(Actions,AppendPointer(At,TEXT("action")),C.Actions,S));
 }

 bool Components(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  if (const auto V=FindExactField(O,TEXT("hull")))
  {
   const FString P=AppendPointer(At,TEXT("hull"));TSharedPtr<FJsonObject> Hull;
   if (!RequireObject(V,P,Hull,S)||!CheckAllowedKeys(*Hull,{TEXT("ac"),TEXT("hp"),TEXT("dt"),TEXT("acFrom")},P,S)||
       !Integrity(*Hull,P,R.Hull,S,false)) { return false; }
   if (R.Hull.HitPoints<0||R.Hull.ArmorClass<0) { return Fail(S,Codes::MissingRequiredField,P,TEXT("Expected hull AC and hit points.")); }
  }
  using K=EDnd5eVehicleComponentKind;
  const struct { const TCHAR* Key;K Type; } Groups[]={
   {TEXT("control"),K::Control},{TEXT("movement"),K::Movement},{TEXT("weapon"),K::Weapon},{TEXT("station"),K::Station}};
  for (const auto& Group:Groups)
  {
   const auto V=FindExactField(O,Group.Key);if (!V) { continue; }
   if (!Each(V,AppendPointer(At,Group.Key),S,[&](const Value& Item,const FString& Path)
   {
    TSharedPtr<FJsonObject> Part;auto& C=R.Components.AddDefaulted_GetRef();C.Kind=Group.Type;
    return RequireObject(Item,Path,Part,S)&&Component(*Part,Path,C,S);
   })) { return false; }
  }
  return true;
 }
}
