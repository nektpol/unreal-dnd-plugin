#include "Readers/Options/Dnd5eJsonOptionValues.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"
namespace
{
 using namespace Dnd5eJsonReader;using namespace Dnd5eJsonReader::GrantValues;
 bool Strings(const TSharedPtr<FJsonValue>& V,const FString& At,TArray<FString>& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(V,At,A,S)) { return false; }
  if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Option string list limit exceeded.")); }
  for (int32 I=0;I<A->Num();++I) { FString T;if (!Text((*A)[I],AppendPointer(At,FString::FromInt(I)),T,S)) { return false; }Out.Add(MoveTemp(T)); }return true;
 }
 bool Choice(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eProficiencyChoice& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("from"),TEXT("fromFilter"),TEXT("count")},At,S)) { return false; }
  const auto From=FindExactField(*O,TEXT("from")),Filter=FindExactField(*O,TEXT("fromFilter"));
  if ((From.IsValid()+Filter.IsValid())!=1) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Choose from one explicit list or filter.")); }
  if (From&&(!Strings(From,AppendPointer(At,TEXT("from")),Out.From,S)||Out.From.IsEmpty())) { return false; }
  Out.bFromPools=Out.From.Contains(TEXT("anySkill"))||Out.From.Contains(TEXT("anyTool"))||Out.From.Contains(TEXT("anyLanguage"));
  if (Filter&&!Text(Filter,AppendPointer(At,TEXT("fromFilter")),Out.Filter,S)) { return false; }
  if (const auto Count=FindExactField(*O,TEXT("count"))) { if (!Int(Count,AppendPointer(At,TEXT("count")),1,From&&!Out.bFromPools?Out.From.Num():1024,Out.Count,S)) { return false; } }return true;
 }
 bool Options(const TSharedPtr<FJsonValue>& V,const FString& At,TArray<FDnd5eProficiencyOption>& Out,FReadState& S,bool bDamage=false)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(V,At,A,S)||A->Num()>1024) { return false; }
  // Damage/condition arrays grant all members; proficiency arrays are alternatives.
  if (bDamage) { Out.AddDefaulted(); }
  for (int32 I=0;I<A->Num();++I)
  {
   const auto& X=(*A)[I];const FString P=AppendPointer(At,FString::FromInt(I));FDnd5eProficiencyOption Op;
   if (!Metadata(X,P,Op.Metadata,S)) { return false; }
   if (bDamage&&X->Type==EJson::String) { FString T;if (!Text(X,P,T,S)) { return false; }Op.Fixed.Add(T); }
   else
   {
    TSharedPtr<FJsonObject> O;if (!RequireObject(X,P,O,S)) { return false; }
    for (const auto& K:Keys(*O))
    {
     const auto F=FindExactField(*O,*K);const FString Q=AppendPointer(P,K);
     if (K==TEXT("choose"))
     {
      TArray<TSharedPtr<FJsonValue>> C=F->Type==EJson::Array?F->AsArray():TArray<TSharedPtr<FJsonValue>>{F};
      for (int32 J=0;J<C.Num();++J) { FDnd5eProficiencyChoice Ch;if (!Choice(C[J],F->Type==EJson::Array?AppendPointer(Q,FString::FromInt(J)):Q,Ch,S)) { return false; }Op.Choices.Add(MoveTemp(Ch)); }
     }
     else if (K==TEXT("any")||K==TEXT("anyArtisansTool")||K==TEXT("anyMusicalInstrument")||K==TEXT("anyProficientSkill")||K==TEXT("anyStandard")||K==TEXT("anyGamingSet")||K==TEXT("anyLanguage")||K==TEXT("anyTool"))
     { FDnd5eProficiencyChoice Ch;Ch.Pool=K;if (!Int(F,Q,1,1024,Ch.Count,S)) { return false; }Op.Choices.Add(MoveTemp(Ch)); }
     else if (F->Type==EJson::Boolean&&F->AsBool()) { Op.Fixed.Add(K); }
     else { return Fail(S,Codes::UnsupportedRequiredValue,Q,TEXT("Unsupported training grant.")); }
    }
   }
   if (Op.Fixed.IsEmpty()&&Op.Choices.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Empty grant alternative.")); }
   if (bDamage) { Out[0].Fixed.Append(Op.Fixed);Out[0].Choices.Append(Op.Choices); }else { Out.Add(MoveTemp(Op)); }
  }return true;
 }
 bool SelectorObject(const TSharedPtr<FJsonValue>& V,const FString& At,FGameplayTag Category,FDnd5eRecordSelector& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("name"),TEXT("source"),TEXT("visible"),TEXT("visibleStats"),TEXT("subrace"),TEXT("displayEntry")},At,S)||!ReadRequiredString(*O,TEXT("name"),At,Out.Name,S)) { return false; }
  Out.Category=Category;if (FindExactField(*O,TEXT("source"))) { Out.bHasSource=true;if (!ReadRequiredString(*O,TEXT("source"),At,Out.SourceId,S)) { return false; } }return true;
 }
 bool Requirement(const FString& Key,const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eOptionRequirement& Out,FReadState& S)
 {
  using K=EDnd5eOptionRequirementKind;
  const TMap<FString,K> Kinds={{TEXT("level"),K::Level},{TEXT("ability"),K::Ability},{TEXT("feat"),K::Feat},{TEXT("optionalfeature"),K::OptionalFeature},{TEXT("race"),K::Species},{TEXT("background"),K::Background},{TEXT("spell"),K::Spell},{TEXT("proficiency"),K::Proficiency},{TEXT("campaign"),K::Campaign},{TEXT("feature"),K::Feature},{TEXT("item"),K::Item},{TEXT("pact"),K::Pact},{TEXT("featCategory"),K::FeatCategory},{TEXT("exclusiveFeatCategory"),K::ExclusiveFeatCategory},{TEXT("spellcasting"),K::Spellcasting},{TEXT("spellcasting2020"),K::Spellcasting2020},{TEXT("spellcastingFeature"),K::SpellcastingFeature},{TEXT("other"),K::Other},{TEXT("otherSummary"),K::OtherSummary},
   {TEXT("membership"),K::Membership},{TEXT("spellcastingFocus"),K::SpellcastingFocus},{TEXT("expertise"),K::Expertise}};
  const auto* Kind=Kinds.Find(Key);if (!Kind) { return Fail(S,Codes::UnsupportedRequiredValue,At,TEXT("Unsupported prerequisite predicate.")); }Out.Kind=*Kind;if (!Metadata(V,At,Out.Metadata,S)) { return false; }
  if (*Kind==K::Level)
  {
   if (V->Type==EJson::Number) { return Int(V,At,1,20,Out.Level,S); }
   TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("level"),TEXT("class"),TEXT("subclass")},At,S)||!Int(FindExactField(*O,TEXT("level")),AppendPointer(At,TEXT("level")),1,20,Out.Level,S)) { return false; }
   if (const auto C=FindExactField(*O,TEXT("class")))
   {
    const FString P=AppendPointer(At,TEXT("class"));if (!SelectorObject(C,P,Dnd5e::Category::Class,Out.Class,S)||!ReadOptionalBool(*C->AsObject(),TEXT("visible"),P,Out.bVisible,S)||!ReadOptionalBool(*C->AsObject(),TEXT("visibleStats"),P,Out.bVisibleStats,S)) { return false; }
   }
   if (const auto C=FindExactField(*O,TEXT("subclass"))) { if (!SelectorObject(C,AppendPointer(At,TEXT("subclass")),Dnd5e::Category::Subclass,Out.Subclass,S)) { return false; } }return true;
  }
  if (*Kind==K::Ability)
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(V,At,A,S)||A->IsEmpty()||A->Num()>64) { return false; }
   for (int32 I=0;I<A->Num();++I)
   {
    FDnd5eAbilityRequirements Req;const FString P=AppendPointer(At,FString::FromInt(I));if (!ReadAbilityRequirements((*A)[I],P,Req,S)||Req.AllOf.IsEmpty()||!Req.AnyGroups.IsEmpty()||!Req.Entries.IsEmpty()) { return false; }
    FDnd5eAbilityMinimumGroup G;G.Minimums=MoveTemp(Req.AllOf);Out.AbilityAlternatives.Add(MoveTemp(G));
   }return true;
  }
  if (*Kind==K::Spellcasting||*Kind==K::Spellcasting2020||*Kind==K::SpellcastingFeature)
  { if (V->Type!=EJson::Boolean) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected a spellcasting predicate flag.")); }Out.bFlag=V->AsBool();return true; }
  if (*Kind==K::Pact) { FString T;if (!Text(V,At,T,S)) { return false; }Out.Values.Add(T);return true; }
  if (*Kind==K::Other||*Kind==K::OtherSummary)
  {
   FString T;if (*Kind==K::Other) { if (!Text(V,At,T,S)) { return false; } }
   else { TSharedPtr<FJsonObject> O;if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("entry"),TEXT("entrySummary")},At,S)||!ReadRequiredString(*O,TEXT("entry"),At,T,S)) { return false; }if (FindExactField(*O,TEXT("entrySummary"))&&!ReadRequiredString(*O,TEXT("entrySummary"),At,Out.Summary,S)) { return false; } }
   return ReadInlines(T,At,Out.Display,S);
  }
  if (*Kind==K::Membership||*Kind==K::SpellcastingFocus)
  {
   if (*Kind==K::SpellcastingFocus&&V->Type==EJson::Boolean&&V->AsBool()) { Out.bFlag=true;return true; }
   if (!Strings(V,At,Out.Values,S)) { return false; }
   return !Out.Values.IsEmpty()||Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected at least one prerequisite choice."));
  }
  if (*Kind==K::Proficiency||*Kind==K::Expertise)
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(V,At,A,S)) { return false; }
   if (A->IsEmpty()||A->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected proficiency alternatives.")); }
   for (int32 I=0;I<A->Num();++I)
   {
    TSharedPtr<FJsonObject> O;const FString P=AppendPointer(At,FString::FromInt(I));
    if (!RequireObject((*A)[I],P,O,S)||!CheckAllowedKeys(*O,{TEXT("armor"),TEXT("weapon"),TEXT("weaponGroup"),TEXT("skill")},P,S)) { return false; }
    auto& Op=Out.ProficiencyAlternatives.AddDefaulted_GetRef();
    for (const auto& F:Keys(*O))
    {
     const auto Input=FindExactField(*O,*F);const auto Path=AppendPointer(P,F);
     if (F==TEXT("skill"))
     {
      if (Input->Type==EJson::Boolean&&Input->AsBool())
      { auto& Pred=Op.AllOf.AddDefaulted_GetRef();Pred.Domain=F;Pred.bAny=true;continue; }
      TArray<FString> Skills;if (!Strings(Input,Path,Skills,S)) { return false; }
      if (Skills.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected one or more skills.")); }
      for (const auto& Skill:Skills) { auto& Pred=Op.AllOf.AddDefaulted_GetRef();Pred.Domain=F;Pred.Value=Skill; }
     }
     else
     {
      if (*Kind==K::Expertise) { return Fail(S,Codes::UnsupportedRequiredValue,Path,TEXT("Only skill expertise is supported.")); }
      auto& Pred=Op.AllOf.AddDefaulted_GetRef();Pred.Domain=F;
      if (!Text(Input,Path,Pred.Value,S)) { return false; }
     }
    }
    if (Op.AllOf.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Empty proficiency alternative.")); }
   }
   return true;
  }
  if (*Kind==K::Feat||*Kind==K::OptionalFeature||*Kind==K::Species||*Kind==K::Background||*Kind==K::Spell)
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(V,At,A,S)||A->Num()>1024) { return false; }
   const FGameplayTag Cat=*Kind==K::Feat?Dnd5e::Category::Feat:*Kind==K::OptionalFeature?Dnd5e::Category::OptionalFeature:*Kind==K::Species?Dnd5e::Category::Species:*Kind==K::Background?Dnd5e::Category::Background:Dnd5e::Category::Spell;
   for (int32 I=0;I<A->Num();++I)
   {
    const FString P=AppendPointer(At,FString::FromInt(I));const auto& X=(*A)[I];FDnd5eOptionRequirementChoice C;
    if (X->Type==EJson::String)
    {
     FString Uid=X->AsString(),Suffix;const FString OriginalUid=Uid;if (*Kind==K::Spell&&OriginalUid.Split(TEXT("#"),&Uid,&Suffix)) { C.SpellSuffix=Suffix; }
     TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);if (Parts.IsEmpty()||Parts.Num()>3||!IsValidIdentityText(Parts[0])) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid prerequisite UID.")); }
     C.Selector.Category=Cat;C.Selector.Name=Parts[0];C.Selector.bHasSource=Parts.Num()>1&&!Parts[1].IsEmpty();if (C.Selector.bHasSource) { C.Selector.SourceId=Parts[1]; }
     if (Parts.Num()>2&&!ReadInlines(Parts[2],P,C.Display,S)) { return false; }
    }
    else if (*Kind==K::Spell)
    { TSharedPtr<FJsonObject> O;FString T;if (!RequireObject(X,P,O,S)||!CheckAllowedKeys(*O,{TEXT("choose"),TEXT("entry"),TEXT("entrySummary")},P,S)||!ReadRequiredString(*O,TEXT("choose"),P,C.Filter,S)||!ReadRequiredString(*O,TEXT("entry"),P,T,S)||!ReadInlines(T,P,C.Display,S)) { return false; }if (FindExactField(*O,TEXT("entrySummary"))&&!ReadRequiredString(*O,TEXT("entrySummary"),P,C.Summary,S)) { return false; } }
    else
    {
     if (!SelectorObject(X,P,Cat,C.Selector,S)) { return false; }const auto O=X->AsObject();
     if (FindExactField(*O,TEXT("subrace"))&&!ReadRequiredString(*O,TEXT("subrace"),P,C.Subspecies,S)) { return false; }
     if (FindExactField(*O,TEXT("displayEntry"))) { FString T;if (!ReadRequiredString(*O,TEXT("displayEntry"),P,T,S)||!ReadInlines(T,P,C.Display,S)) { return false; } }
    }
    Out.Choices.Add(MoveTemp(C));
   }return true;
  }
  return Strings(V,At,Out.Values,S);
 }
}
namespace Dnd5eJsonReader
{
 using namespace GrantValues;
 bool ReadRequirementsAndHints(const FJsonObject& O,const FString& At,TArray<FDnd5eOptionPrerequisite>& Prerequisites,
  EDnd5eDataAvailability& TextHint,EDnd5eDataAvailability& ImageHint,FReadState& S)
 {
  for (const TCHAR* F:{TEXT("hasFluff"),TEXT("hasFluffImages")})
  {
   if (!FindExactField(O,F)) { continue; }
   bool Flag=false;if (!ReadOptionalBool(O,F,At,Flag,S)) { return false; }
   auto& Hint=FCString::Strcmp(F,TEXT("hasFluff"))==0?TextHint:ImageHint;
   Hint=Flag?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
  }
  if (const auto V=FindExactField(O,TEXT("prerequisite")))
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,TEXT("prerequisite"));if (!RequireArray(V,P,A,S)) { return false; }
   if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Prerequisite limit exceeded.")); }
   for (int32 I=0;I<A->Num();++I)
   {
    TSharedPtr<FJsonObject> Alt;FDnd5eOptionPrerequisite Req;const FString Q=AppendPointer(P,FString::FromInt(I));if (!RequireObject((*A)[I],Q,Alt,S)||!Metadata((*A)[I],Q,Req.Metadata,S)) { return false; }
    for (const auto& F:Keys(*Alt))
    {
     const FString Path=AppendPointer(Q,F);
     if (F.Equals(TEXT("note"),ESearchCase::CaseSensitive))
     {
      FString Note;
      if (!Text(FindExactField(*Alt,*F),Path,Note,S)||!ReadInlines(Note,Path,Req.Note,S)) { return false; }
      continue;
     }
     FDnd5eOptionRequirement R;
     if (!Requirement(F,FindExactField(*Alt,*F),Path,R,S)) { return false; }
     Req.AllOf.Add(MoveTemp(R));
    }
    if (Req.AllOf.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Expected a prerequisite condition.")); }
    Prerequisites.Add(MoveTemp(Req));
   }
  }
  return true;
 }
 template<typename Record>
 bool ReadSharedDeclarations(const FJsonObject& O,const FString& At,Record& Out,FReadState& S,bool bOrigin)
 {
  if (!ReadRequirementsAndHints(O,At,Out.Prerequisites,Out.SupplementaryTextHint,Out.SupplementaryImagesHint,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("ability")))
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,TEXT("ability"));if (!RequireArray(V,P,A,S)||A->Num()>1024) { return false; }
   for (int32 I=0;I<A->Num();++I)
   {
    TSharedPtr<FJsonObject> Op;FDnd5eAbilityIncreaseOption G;const FString Q=AppendPointer(P,FString::FromInt(I));if (!RequireObject((*A)[I],Q,Op,S)||!Metadata((*A)[I],Q,G.Metadata,S)||!ReadOptionalBool(*Op,TEXT("hidden"),Q,G.bHidden,S)) { return false; }
    if (const auto Max=FindExactField(*Op,TEXT("max"))) { if (!Int(Max,AppendPointer(Q,TEXT("max")),1,30,G.Maximum,S)) { return false; } }
    for (const auto& F:Keys(*Op))
    {
     if (F==TEXT("max")||F==TEXT("hidden")) { continue; }const auto X=FindExactField(*Op,*F);const FString R=AppendPointer(Q,F);
     if (F==TEXT("choose"))
     {
      TSharedPtr<FJsonObject> C;if (!RequireObject(X,R,C,S)) { return false; }
      if (const auto Weighted=FindExactField(*C,TEXT("weighted")))
      {
       if (!CheckAllowedKeys(*C,{TEXT("weighted")},R,S)||!RequireObject(Weighted,R,C,S)||!CheckAllowedKeys(*C,{TEXT("from"),TEXT("weights")},R,S)) { return false; }
       const TArray<TSharedPtr<FJsonValue>>* Weights=nullptr;
       if (!RequireArray(FindExactField(*C,TEXT("weights")),R,Weights,S)||Weights->IsEmpty()||Weights->Num()>6) { return Fail(S,Codes::InvalidFieldValue,R,TEXT("Expected one to six ability weights.")); }
       for (const auto& W:*Weights) { int32 Weight;if (!Int(W,R,1,30,Weight,S)) { return false; }G.Weights.Add(Weight); }
       G.Count=G.Weights.Num();
      }
      else if (!CheckAllowedKeys(*C,{TEXT("from"),TEXT("count"),TEXT("amount"),TEXT("entry")},R,S)) { return false; }
      TArray<FString> From;if (!Strings(FindExactField(*C,TEXT("from")),AppendPointer(R,TEXT("from")),From,S)) { return false; }
      for (const auto& Ab:From) { const auto T=Ability(Ab);if (!T.IsValid()||G.ChooseFrom.HasTagExact(T)) { return Fail(S,Codes::InvalidFieldValue,R,TEXT("Invalid ability choice.")); }G.ChooseFrom.AddTag(T); }
      if (const auto Count=FindExactField(*C,TEXT("count"))) { if (!Int(Count,R,1,6,G.Count,S)) { return false; } }
      if (const auto Amount=FindExactField(*C,TEXT("amount"))) { if (!Int(Amount,R,1,30,G.Amount,S)) { return false; } }
      if (const auto Entry=FindExactField(*C,TEXT("entry"))) { FString T;if (!Text(Entry,R,T,S)||!ReadInlines(T,AppendPointer(R,TEXT("entry")),G.Display,S)) { return false; } }
     }
     else { FDnd5eAbilityIncrease AInc;AInc.Ability=Ability(F);if (!AInc.Ability.IsValid()||!Int(X,R,bOrigin?-30:1,30,AInc.Amount,S)||AInc.Amount==0) { return false; }G.Fixed.Add(AInc); }
    }Out.AbilityIncreases.Add(MoveTemp(G));
   }
  }
  for (const TCHAR* Field:{TEXT("skillProficiencies"),TEXT("toolProficiencies"),TEXT("languageProficiencies"),TEXT("armorProficiencies"),TEXT("weaponProficiencies"),TEXT("savingThrowProficiencies"),TEXT("skillToolLanguageProficiencies"),TEXT("expertise"),TEXT("resist"),TEXT("immune"),TEXT("conditionImmune"),TEXT("vulnerable")})
  {
   if (const auto V=FindExactField(O,Field)) { FDnd5eOptionGrant G;G.Field=Field;const FString P=AppendPointer(At,Field);if (!Metadata(V,P,G.Metadata,S)||!Options(V,P,G.Alternatives,S,G.Field==TEXT("resist")||G.Field==TEXT("immune")||G.Field==TEXT("conditionImmune")||G.Field==TEXT("vulnerable"))) { return false; }Out.Grants.Add(MoveTemp(G)); }
  }
  for (const TCHAR* Field:{TEXT("senses"),TEXT("bonusSenses")})
  {
   if (const auto V=FindExactField(O,Field))
   {
    const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,Field);if (!RequireArray(V,P,A,S)||A->Num()>1024) { return false; }
    for (int32 I=0;I<A->Num();++I)
    {
     TSharedPtr<FJsonObject> Sense;const FString Q=AppendPointer(P,FString::FromInt(I));if (!RequireObject((*A)[I],Q,Sense,S)) { return false; }
     for (const auto& F:Keys(*Sense)) { FDnd5eOptionSense G;G.Sense=F;G.bIsBonus=FCString::Strcmp(Field,TEXT("bonusSenses"))==0;G.Distance.Unit=EDnd5eDistanceUnit::Feet;if (!ReadNonnegativeNumber(FindExactField(*Sense,*F),AppendPointer(Q,F),G.Distance.Amount,S)||!Metadata(FindExactField(*Sense,*F),AppendPointer(Q,F),G.Metadata,S)) { return false; }Out.Senses.Add(MoveTemp(G)); }
    }
   }
  }
  if (const auto V=FindExactField(O,TEXT("additionalSpells"))) { if (!ReadAdditionalSpells(V,AppendPointer(At,TEXT("additionalSpells")),Out.AdditionalSpells,S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("traitTags"))) { if (!Strings(V,AppendPointer(At,TEXT("traitTags")),Out.TraitLabels,S)) { return false; } }
  return ReadSourceCitations(O,TEXT("otherSources"),At,Out.OtherSources,S)&&ReadSourceCitations(O,TEXT("additionalSources"),At,Out.AdditionalSources,S);
 }
 bool ReadOriginDeclarations(const FJsonObject& O,const FString& At,FDnd5eOriginRecord& Out,FReadState& S)
 { return ReadSharedDeclarations(O,At,Out,S,true); }
 bool ReadOptionValues(const FJsonObject& O,const FString& At,FDnd5eCharacterOption& Out,FReadState& S)
 {
  if (!ReadSharedDeclarations(O,At,Out,S,false)) { return false; }
  if (const auto V=FindExactField(O,TEXT("optionalfeatureProgression"))) { if (!ReadGrantProgressions(V,AppendPointer(At,TEXT("optionalfeatureProgression")),Dnd5e::Category::OptionalFeature,Out.GrantProgressions,S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("featProgression"))) { if (!ReadGrantProgressions(V,AppendPointer(At,TEXT("featProgression")),Dnd5e::Category::Feat,Out.GrantProgressions,S)) { return false; } }
  const auto Types=FindExactField(O,TEXT("optionType"));
  const FString TypePath=AppendPointer(At,TEXT("optionType"));
  if (Out.Identity.Category==Dnd5e::Category::CharacterOption)
  {
   if (!Types) { return Fail(S,Codes::MissingRequiredField,TypePath,TEXT("Missing character creation option types.")); }
   if (!Strings(Types,TypePath,Out.CreationTypes,S)) { return false; }
   if (Out.CreationTypes.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,TypePath,TEXT("Supply at least one creation type.")); }
  }
  else if (Types) { return Fail(S,Codes::InvalidFieldValue,TypePath,TEXT("Only character creation options declare optionType.")); }
  if (const auto V=FindExactField(O,TEXT("featureType"))) { if (!Strings(V,AppendPointer(At,TEXT("featureType")),Out.FeatureTypes,S)) { return false; } }
  if (FindExactField(O,TEXT("category"))&&!ReadRequiredString(O,TEXT("category"),At,Out.FeatCategory,S)) { return false; }
  Out.bHasRepeatable=FindExactField(O,TEXT("repeatable")).IsValid();
  if (!ReadOptionalBool(O,TEXT("repeatable"),At,Out.bRepeatable,S)||!ReadOptionalBool(O,TEXT("repeatableHidden"),At,Out.bRepeatableHidden,S)||!ReadOptionalBool(O,TEXT("isClassFeatureVariant"),At,Out.bIsVariantFeature,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("consumes")))
  {
   TSharedPtr<FJsonObject> C;const FString P=AppendPointer(At,TEXT("consumes"));if (!RequireObject(V,P,C,S)||!CheckAllowedKeys(*C,{TEXT("name"),TEXT("amount"),TEXT("amountMin"),TEXT("amountMax")},P,S)||!ReadRequiredString(*C,TEXT("name"),P,Out.ConsumedResource,S)) { return false; }
   if (const auto A=FindExactField(*C,TEXT("amount"))) { Out.bHasResourceAmount=true;if (!Int(A,AppendPointer(P,TEXT("amount")),0,MAX_int32,Out.ResourceAmount,S)) { return false; } }
   if (FindExactField(*C,TEXT("amountMin"))||FindExactField(*C,TEXT("amountMax"))) { Out.bHasResourceRange=true;if (!Int(FindExactField(*C,TEXT("amountMin")),P,0,MAX_int32,Out.ResourceMinimum,S)||!Int(FindExactField(*C,TEXT("amountMax")),P,Out.ResourceMinimum,MAX_int32,Out.ResourceMaximum,S)) { return false; } }
  }
  return true;
 }
}
