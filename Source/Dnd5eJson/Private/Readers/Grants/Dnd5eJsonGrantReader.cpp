// Developed by Neko Creative Technologies
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Dnd5eTags.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::GrantValues;
 bool Strings(const TSharedPtr<FJsonValue>& V,const FString& At,TArray<FString>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr; if (!RequireArray(V,At,A,S)) { return false; }
  if (A->IsEmpty() || A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Expected 1 to 1024 choice values.")); }
  for (int32 I=0;I<A->Num();++I)
  {
   FString T; if (!Text((*A)[I],AppendPointer(At,FString::FromInt(I)),T,S)) { return false; }
   if (Out.Contains(T)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Duplicate choice value.")); } Out.Add(MoveTemp(T));
  } return true;
 }
 bool Minimums(const FJsonObject& O,const FString& At,TArray<FDnd5eAbilityScoreMinimum>& Out,FReadState& S,bool bOuter)
 {
  for (const auto& K:Keys(O))
  {
   const auto Tag=Ability(K);
   if (!Tag.IsValid())
   {
    if (bOuter&&(K==TEXT("or")||K==TEXT("entries"))) { continue; }
    return Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(At,K),TEXT("Unsupported ability requirement field."));
   }
   FDnd5eAbilityScoreMinimum M;M.Ability=Tag;
   if (!Int(FindExactField(O,*K),AppendPointer(At,K),1,30,M.Minimum,S)) { return false; } Out.Add(M);
  } return true;
 }
 bool Option(const TSharedPtr<FJsonValue>& V,const FString& At,EDnd5eProficiencyDomain Domain,FDnd5eProficiencyOption& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)||!Metadata(V,At,Out.Metadata,S)) { return false; }
  for (const auto& K:Keys(*O))
  {
   const auto Field=FindExactField(*O,*K);const FString P=AppendPointer(At,K);
   if (K==TEXT("choose"))
   {
    TSharedPtr<FJsonObject> C;FDnd5eProficiencyChoice Choice;
    if (!RequireObject(Field,P,C,S)||!CheckAllowedKeys(*C,{TEXT("from"),TEXT("count")},P,S)||!Strings(FindExactField(*C,TEXT("from")),AppendPointer(P,TEXT("from")),Choice.From,S)) { return false; }
    if (const auto Count=FindExactField(*C,TEXT("count"))) { if (!Int(Count,AppendPointer(P,TEXT("count")),1,Choice.From.Num(),Choice.Count,S)) { return false; } }
    Out.Choices.Add(MoveTemp(Choice));
   }
   else if (K==TEXT("any") || K==TEXT("anyArtisansTool") || K==TEXT("anyMusicalInstrument"))
   {
    if ((K==TEXT("any")&&Domain!=EDnd5eProficiencyDomain::Skill)||(K!=TEXT("any")&&Domain!=EDnd5eProficiencyDomain::Tool)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Choice pool does not belong to this proficiency domain.")); }
    FDnd5eProficiencyChoice Choice;Choice.Pool=K;
    if (!Int(Field,P,1,1024,Choice.Count,S)) { return false; } Out.Choices.Add(MoveTemp(Choice));
   }
   else if (K==TEXT("all"))
   {
    TSharedPtr<FJsonObject> C;FDnd5eProficiencyChoice Choice;Choice.bAll=true;Choice.Count=0;
    if (!RequireObject(Field,P,C,S)||!CheckAllowedKeys(*C,{TEXT("fromFilter")},P,S)||!Text(FindExactField(*C,TEXT("fromFilter")),AppendPointer(P,TEXT("fromFilter")),Choice.Filter,S)) { return false; }
    Out.Choices.Add(MoveTemp(Choice));
   }
   else
   {
    if (K.TrimStartAndEnd().IsEmpty()||Field->Type!=EJson::Boolean||!Field->AsBool()) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Fixed proficiency must be an explicit true flag.")); }
    Out.Fixed.Add(K);
   }
  }
  if (Out.Fixed.IsEmpty()&&Out.Choices.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Empty proficiency alternative.")); } return true;
 }
 bool Display(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eProficiencyDisplay& Out,FReadState& S)
 {
  FString T;
  if (V->Type==EJson::String) { if (!Text(V,At,Out.Proficiency,S)) { return false; } T=Out.Proficiency; }
  else
  {
   TSharedPtr<FJsonObject> O;
   if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("proficiency"),TEXT("full"),TEXT("optional")},At,S)||!ReadRequiredString(*O,TEXT("proficiency"),At,Out.Proficiency,S)||!ReadOptionalBool(*O,TEXT("optional"),At,Out.bOptional,S)) { return false; }
   T=Out.Proficiency;if (const auto Full=FindExactField(*O,TEXT("full"))) { if (!Text(Full,AppendPointer(At,TEXT("full")),T,S)) { return false; } }
  }
  return ReadInlines(T,At,Out.Display,S)&&Metadata(V,At,Out.Metadata,S);
 }
 bool Steps(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eGrantProgression& Out,FReadState& S)
 {
  if (!V) { return Fail(S,Codes::MissingRequiredField,At,TEXT("Missing level progression.")); }
  if (V->Type==EJson::Array)
  {
   Out.bDense=true;const auto& A=V->AsArray();if (A.IsEmpty()||A.Num()>20) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Dense progression must contain 1 to 20 levels.")); }
   for (int32 I=0;I<A.Num();++I)
   {
    FDnd5eGrantProgressionStep Step;Step.Level=I+1;const FString P=AppendPointer(At,FString::FromInt(I));
    if (!Int(A[I],P,0,MAX_int32,Step.Count,S)||!Metadata(A[I],P,Step.Metadata,S)) { return false; } Out.Steps.Add(MoveTemp(Step));
   }
  }
  else
  {
   TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)) { return false; }
   if (O->Values.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Empty sparse progression.")); }
   for (const auto& K:Keys(*O))
   {
    FDnd5eGrantProgressionStep Step;const FString P=AppendPointer(At,K);
    if (K==TEXT("*")) { Out.bHasWildcardCount=true;if (!Int(FindExactField(*O,*K),P,0,MAX_int32,Out.WildcardCount,S)) { return false; }continue; }
    if (!TryParseBoundedIntegerToken(K,1,20,Step.Level)||FString::FromInt(Step.Level)!=K) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Progression level must be a canonical integer from 1 to 20.")); }
    if (!Int(FindExactField(*O,*K),P,0,MAX_int32,Step.Count,S)||!Metadata(FindExactField(*O,*K),P,Step.Metadata,S)) { return false; } Out.Steps.Add(MoveTemp(Step));
   }
   Out.Steps.Sort([](const auto& A,const auto& B){return A.Level<B.Level;});
  } return true;
 }
}

namespace Dnd5eJsonReader
{
 using namespace GrantValues;
 bool ReadPrimaryAbilities(const TSharedPtr<FJsonValue>& Value,const FString& At,TArray<FDnd5eAbilityGroup>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(Value,At,A,S)) { return false; }
  if (A->IsEmpty()||A->Num()>64) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Expected 1 to 64 primary ability alternatives.")); }
  for (int32 I=0;I<A->Num();++I)
  {
   const FString P=AppendPointer(At,FString::FromInt(I));TSharedPtr<FJsonObject> O;FDnd5eAbilityGroup G;
   if (!RequireObject((*A)[I],P,O,S)) { return false; }
   for (const auto& K:Keys(*O))
   {
    const auto V=FindExactField(*O,*K);const auto Tag=Ability(K);
    if (!Tag.IsValid()||V->Type!=EJson::Boolean||!V->AsBool()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(P,K),TEXT("Primary abilities must be known ability flags set to true.")); } G.Abilities.AddTag(Tag);
   }
   if (G.Abilities.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Empty primary ability alternative.")); } Out.Add(MoveTemp(G));
  } return true;
 }
 bool ReadAbilityRequirements(const TSharedPtr<FJsonValue>& Value,const FString& At,FDnd5eAbilityRequirements& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;if (!RequireObject(Value,At,O,S)||!Minimums(*O,At,Out.AllOf,S,true)||!Metadata(Value,At,Out.Metadata,S)) { return false; }
  if (const auto Or=FindExactField(*O,TEXT("or")))
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,TEXT("or"));if (!RequireArray(Or,P,A,S)) { return false; }
   if (A->IsEmpty()||A->Num()>64) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Invalid requirement alternatives.")); }
   for (int32 I=0;I<A->Num();++I)
   {
    TSharedPtr<FJsonObject> G;FDnd5eAbilityMinimumGroup Group;const FString Q=AppendPointer(P,FString::FromInt(I));
    if (!RequireObject((*A)[I],Q,G,S)||!Minimums(*G,Q,Group.Minimums,S,false)) { return false; }
    if (Group.Minimums.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Empty OR group.")); } Out.AnyGroups.Add(MoveTemp(Group));
   }
  }
  if (const auto Entries=FindExactField(*O,TEXT("entries"))) { if (!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),Out.Entries,S)) { return false; } } return true;
 }
 bool ReadProficiencyGrants(const TSharedPtr<FJsonValue>& Value,const FString& At,TArray<FDnd5eProficiencyGrant>& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;
  if (!RequireObject(Value,At,O,S)||!CheckAllowedKeys(*O,{TEXT("skills"),TEXT("armor"),TEXT("armorProficiencies"),TEXT("weapons"),TEXT("weaponProficiencies"),TEXT("tools"),TEXT("toolProficiencies")},At,S)) { return false; }
  const struct { EDnd5eProficiencyDomain Domain;const TCHAR* Structured;const TCHAR* Display; } Kinds[]={
   {EDnd5eProficiencyDomain::Skill,TEXT("skills"),nullptr},{EDnd5eProficiencyDomain::Armor,TEXT("armorProficiencies"),TEXT("armor")},
   {EDnd5eProficiencyDomain::Weapon,TEXT("weaponProficiencies"),TEXT("weapons")},{EDnd5eProficiencyDomain::Tool,TEXT("toolProficiencies"),TEXT("tools")}};
  for (const auto& K:Kinds)
  {
   const auto Structured=FindExactField(*O,K.Structured),Rendered=K.Display?FindExactField(*O,K.Display):nullptr;
   if (!Structured&&!Rendered) { continue; } FDnd5eProficiencyGrant G;G.Domain=K.Domain;
   if (!Metadata(Structured?Structured:Rendered,AppendPointer(At,Structured?K.Structured:K.Display),G.Metadata,S)) { return false; }
   if (Structured)
   {
    const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,K.Structured);if (!RequireArray(Structured,P,A,S)) { return false; }
    if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Too many proficiency alternatives.")); }
    for (int32 I=0;I<A->Num();++I) { FDnd5eProficiencyOption Op;if (!Option((*A)[I],AppendPointer(P,FString::FromInt(I)),K.Domain,Op,S)) { return false; } G.Alternatives.Add(MoveTemp(Op)); }
   }
   if (Rendered)
   {
    const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,K.Display);if (!RequireArray(Rendered,P,A,S)) { return false; }
    if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Too many proficiency display entries.")); }
    for (int32 I=0;I<A->Num();++I) { FDnd5eProficiencyDisplay D;if (!Display((*A)[I],AppendPointer(P,FString::FromInt(I)),D,S)) { return false; } G.Display.Add(MoveTemp(D)); }
   }
   Out.Add(MoveTemp(G));
  } return true;
 }
 bool ReadGrantProgressions(const TSharedPtr<FJsonValue>& Value,const FString& At,FGameplayTag Category,TArray<FDnd5eGrantProgression>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(Value,At,A,S)) { return false; }
  if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Too many grant progressions.")); }
  for (int32 I=0;I<A->Num();++I)
  {
   const FString P=AppendPointer(At,FString::FromInt(I));TSharedPtr<FJsonObject> O;FDnd5eGrantProgression G;G.Category=Category;
   const bool bFeat=Category==Dnd5e::Category::Feat;G.FilterField=bFeat?TEXT("category"):TEXT("featureType");
   if (!RequireObject((*A)[I],P,O,S)||!CheckAllowedKeys(*O,{TEXT("name"),bFeat?TEXT("category"):TEXT("featureType"),TEXT("progression"),TEXT("required")},P,S)||
    !ReadRequiredString(*O,TEXT("name"),P,G.Name,S)||!Strings(FindExactField(*O,*G.FilterField),AppendPointer(P,G.FilterField),G.Filters,S)||
    !Steps(FindExactField(*O,TEXT("progression")),AppendPointer(P,TEXT("progression")),G,S)||!Metadata((*A)[I],P,G.Metadata,S)) { return false; }
   if (const auto Required=FindExactField(*O,TEXT("required")))
   {
    TSharedPtr<FJsonObject> R;const FString Q=AppendPointer(P,TEXT("required"));if (!RequireObject(Required,Q,R,S)) { return false; }
    for (const auto& K:Keys(*R))
    {
     int32 Level=0;if (!TryParseBoundedIntegerToken(K,1,20,Level)||FString::FromInt(Level)!=K) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Q,K),TEXT("Invalid required feature level.")); }
     auto* Step=G.Steps.FindByPredicate([Level](const auto& V){return V.Level==Level;});
     if (!Step) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Q,K),TEXT("Required feature level has no declared progression step.")); }
     TArray<FString> Uids;if (!Strings(FindExactField(*R,*K),AppendPointer(Q,K),Uids,S)) { return false; }
     for (const auto& Uid:Uids)
     {
      TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);FDnd5eRecordSelector Sel;Sel.Category=Category;
      if (Parts.Num()>2||Parts.IsEmpty()||!IsValidIdentityText(Parts[0])||(Parts.Num()==2&&!Parts[1].IsEmpty()&&!IsValidIdentityText(Parts[1]))) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Q,K),TEXT("Malformed required feature UID.")); }
      Sel.Name=Parts[0];Sel.bHasSource=Parts.Num()==2&&!Parts[1].IsEmpty();if (Sel.bHasSource) { Sel.SourceId=Parts[1]; } Step->Required.Add(MoveTemp(Sel));
     }
     if (Step->Required.Num()>Step->Count) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Q,K),TEXT("Required selections exceed the progression count.")); }
    }
   }
   Out.Add(MoveTemp(G));
  } return true;
 }
 bool ReadMasteryProgression(const TSharedPtr<FJsonValue>& Value,const FString& At,TArray<FDnd5eGrantProgression>& Out,FReadState& S)
 {
  FDnd5eGrantProgression G;G.Category=Dnd5e::Category::ItemMastery;
  if (!Steps(Value,At,G,S)||!Metadata(Value,At,G.Metadata,S)) { return false; } Out.Add(MoveTemp(G));return true;
 }
}
