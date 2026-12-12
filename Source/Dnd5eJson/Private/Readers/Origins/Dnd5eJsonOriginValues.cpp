#include "Readers/Origins/Dnd5eJsonOriginValues.h"
#include "Readers/Options/Dnd5eJsonOptionValues.h"
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::GrantValues;
 bool ReadLabels(const FJsonObject& O,const TCHAR* Field,const FString& At,TArray<FString>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,Field);if (!V) { return true; }
  const FString P=AppendPointer(At,Field);const TArray<TSharedPtr<FJsonValue>>* A=nullptr;
  if (!RequireArray(V,P,A,S)||A->IsEmpty()||A->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected 1 to 1024 labels.")); }
  for (const auto& Label:*A) { FString T;if (!Text(Label,P,T,S)) { return false; }Out.Add(MoveTemp(T)); }return true;
 }
 bool ReadSpecies(const FJsonObject& O,const FString& At,FDnd5eOriginRecord& R,FReadState& S)
 {
  auto& Traits=R.Species;
  TArray<FString> Sizes;
  if (!ReadLabels(O,TEXT("size"),At,Sizes,S)||!ReadLabels(O,TEXT("creatureTypes"),At,Traits.CreatureTypes,S)||!ReadLabels(O,TEXT("creatureTypeTags"),At,Traits.CreatureTypeTags,S)) { return false; }
  const TMap<FString,EDnd5eSize> CodesBySize={{TEXT("T"),EDnd5eSize::Tiny},{TEXT("S"),EDnd5eSize::Small},{TEXT("M"),EDnd5eSize::Medium},{TEXT("L"),EDnd5eSize::Large},{TEXT("H"),EDnd5eSize::Huge},{TEXT("G"),EDnd5eSize::Gargantuan}};
  for (const auto& Code:Sizes)
  {
   if (Code==TEXT("V")) { Traits.bVariableSize=true; }
   else if (const auto* Size=CodesBySize.Find(Code)) { Traits.Sizes.Add(*Size); }
   else { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("size")),TEXT("Unknown size code.")); }
  }
  if (const auto V=FindExactField(O,TEXT("sizeEntry")))
  { if (!ReadContent(V,AppendPointer(At,TEXT("sizeEntry")),Traits.SizeDescription.AddDefaulted_GetRef(),S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("speed")))
  {
   const FString P=AppendPointer(At,TEXT("speed"));
   auto AddSpeed=[&](const FString& Mode,const TSharedPtr<FJsonValue>& Value,const FString& Path)
   {
    auto& Speed=Traits.Speeds.AddDefaulted_GetRef();Speed.Mode=Mode;
    if (Value->Type==EJson::Boolean&&Value->AsBool()&&Mode!=TEXT("walk")) { Speed.bEqualsWalk=true;return true; }
    Speed.Distance.Unit=EDnd5eDistanceUnit::Feet;return ReadNonnegativeNumber(Value,Path,Speed.Distance.Amount,S);
   };
   if (V->Type==EJson::Object)
   {
    const auto M=V->AsObject();
    if (M->Values.IsEmpty()||!CheckAllowedKeys(*M,{TEXT("walk"),TEXT("fly"),TEXT("swim"),TEXT("climb"),TEXT("burrow")},P,S)) { return false; }
    for (const TCHAR* Mode:{TEXT("walk"),TEXT("fly"),TEXT("swim"),TEXT("climb"),TEXT("burrow")})
    { if (const auto X=FindExactField(*M,Mode)) { if (!AddSpeed(Mode,X,AppendPointer(P,Mode))) { return false; } } }
   }
   else if (!AddSpeed(TEXT("walk"),V,P)) { return false; }
  }
  for (const TCHAR* Mode:{TEXT("darkvision"),TEXT("blindsight")})
  {
   if (const auto V=FindExactField(O,Mode))
   {
    auto& Sense=R.Senses.AddDefaulted_GetRef();Sense.Sense=Mode;Sense.Distance.Unit=EDnd5eDistanceUnit::Feet;
    const auto P=AppendPointer(At,Mode);if (!ReadNonnegativeNumber(V,P,Sense.Distance.Amount,S)||!Metadata(V,P,Sense.Metadata,S)) { return false; }
   }
  }
  if (const auto V=FindExactField(O,TEXT("age")))
  {
   TSharedPtr<FJsonObject> Age;const auto P=AppendPointer(At,TEXT("age"));
   if (!RequireObject(V,P,Age,S)||!CheckAllowedKeys(*Age,{TEXT("mature"),TEXT("max")},P,S)) { return false; }
   if (const auto X=FindExactField(*Age,TEXT("mature"))) { if (!Int(X,P,0,MAX_int32,Traits.MatureYears,S)) { return false; } }
   if (const auto X=FindExactField(*Age,TEXT("max"))) { if (!Int(X,P,0,MAX_int32,Traits.MaximumYears,S)) { return false; } }
  }
  if (const auto V=FindExactField(O,TEXT("heightAndWeight")))
  {
   TSharedPtr<FJsonObject> HW;const auto P=AppendPointer(At,TEXT("heightAndWeight"));
   if (!RequireObject(V,P,HW,S)||!CheckAllowedKeys(*HW,{TEXT("baseHeight"),TEXT("baseWeight"),TEXT("heightMod"),TEXT("weightMod")},P,S)||
    !Int(FindExactField(*HW,TEXT("baseHeight")),P,0,MAX_int32,Traits.BaseHeightInches,S)||!Int(FindExactField(*HW,TEXT("baseWeight")),P,0,MAX_int32,Traits.BaseWeightPounds,S)||
    !ReadRequiredString(*HW,TEXT("heightMod"),P,Traits.HeightModifier,S)) { return false; }
   if (FindExactField(*HW,TEXT("weightMod"))&&!ReadRequiredString(*HW,TEXT("weightMod"),P,Traits.WeightModifier,S)) { return false; }
  }
  if (const auto V=FindExactField(O,TEXT("soundClip")))
  {
   TSharedPtr<FJsonObject> Clip;FString Type;const auto P=AppendPointer(At,TEXT("soundClip"));
   if (!RequireObject(V,P,Clip,S)||!CheckAllowedKeys(*Clip,{TEXT("type"),TEXT("path")},P,S)||!ReadRequiredString(*Clip,TEXT("type"),P,Type,S)||Type!=TEXT("internal")||
    !ReadRequiredString(*Clip,TEXT("path"),P,Traits.Pronunciation.RelativePath,S)||!Dnd5eMedia::IsDatasetRelativePath(Traits.Pronunciation.RelativePath)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a local pronunciation path.")); }
   Traits.Pronunciation.Kind=EDnd5eMediaReferenceKind::DatasetRelative;
  }
  if (const auto V=FindExactField(O,TEXT("lineage")))
  {
   if (V->Type==EJson::Boolean) { Traits.bIsLineage=V->AsBool(); }
   else { if (!Text(V,AppendPointer(At,TEXT("lineage")),Traits.Lineage,S)) { return false; }Traits.bIsLineage=true; }
  }
  return true;
 }
 bool FeatChoices(const TSharedPtr<FJsonValue>& V,const FString& P,FDnd5eOriginRecord& R,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;
  if (!RequireArray(V,P,A,S)||A->IsEmpty()||A->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid feat alternatives.")); }
  for (int32 I=0;I<A->Num();++I)
  {
   TSharedPtr<FJsonObject> O;const auto Q=AppendPointer(P,FString::FromInt(I));auto& Choice=R.FeatAlternatives.AddDefaulted_GetRef();
   if (!RequireObject((*A)[I],Q,O,S)||O->Values.Num()!=1||!Metadata((*A)[I],Q,Choice.Metadata,S)) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Expected one feat choice per alternative.")); }
   const FString Key=Keys(*O)[0];const auto X=FindExactField(*O,*Key);
   if (Key==TEXT("any")) { if (!Int(X,Q,1,1024,Choice.Count,S)) { return false; } }
   else if (Key==TEXT("anyFromCategory"))
   {
    TSharedPtr<FJsonObject> Filter;
    if (!RequireObject(X,Q,Filter,S)||!CheckAllowedKeys(*Filter,{TEXT("category"),TEXT("count")},Q,S)||!ReadLabels(*Filter,TEXT("category"),Q,Choice.Categories,S)||Choice.Categories.IsEmpty()) { return false; }
    if (const auto Count=FindExactField(*Filter,TEXT("count"))) { if (!Int(Count,Q,1,1024,Choice.Count,S)) { return false; } }
   }
   else
   {
    TArray<FString> Parts;Key.ParseIntoArray(Parts,TEXT("|"),false);FString Display;
    if (X->Type!=EJson::Boolean||!X->AsBool()||Parts.Num()!=2||!TryReadRecordSelector(TEXT("feat"),Parts,Choice.Fixed,Display)||!Choice.Fixed.bHasSource) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Expected a qualified feat grant.")); }
   }
  }
  return true;
 }
}
bool Dnd5eJsonReader::ReadOriginValues(const FJsonObject& O,const FString& At,FDnd5eOriginRecord& Out,FReadState& S)
{
 if (!ReadOriginDeclarations(O,At,Out,S)||!ReadLabels(O,TEXT("alias"),At,Out.Header.Aliases,S)) { return false; }
 if (Out.Identity.Category==Dnd5e::Category::Species&&!ReadSpecies(O,At,Out,S)) { return false; }
 if (FindExactField(O,TEXT("edition"))&&!ReadRequiredString(O,TEXT("edition"),At,Out.Edition,S)) { return false; }
 if (const auto V=FindExactField(O,TEXT("feats"))) { if (!FeatChoices(V,AppendPointer(At,TEXT("feats")),Out,S)) { return false; } }
 if (const auto V=FindExactField(O,TEXT("fromFeature")))
 {
  TSharedPtr<FJsonObject> Flags;
  if (!RequireObject(V,At,Flags,S)||!CheckAllowedKeys(*Flags,{TEXT("feats"),TEXT("additionalSpells")},At,S)) { return false; }
  for (const auto& F:GrantValues::Keys(*Flags)) { bool Flag=false;if (!ReadOptionalBool(*Flags,*F,At,Flag,S)) { return false; }if (Flag) { Out.FromFeature.Add(F); } }
 }
 if (const auto V=FindExactField(O,TEXT("startingEquipment")))
 {
  const auto P=AppendPointer(At,TEXT("startingEquipment"));
  if (!GrantValues::Metadata(V,P,Out.StartingEquipment.Metadata,S)||!ReadEquipmentChoices(V,P,Out.StartingEquipment,S)) { return false; }
 }
 return true;
}
