// Developed by Neko Creative Technologies
#include "Readers/Objects/Dnd5eJsonObjectReader.h"
#include "Catalog/Objects/Dnd5eObjectCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonDefenses.h"
#include "Readers/Dnd5eJsonSize.h"
#include "Readers/Dnd5eJsonSpeeds.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace Dnd5eJsonReader::Objects
{
 bool ReadStat(const FJsonObject& O,const TCHAR* Key,const FString& At,FDnd5eObjectStat& Out,FReadState& S)
 {
  const auto V=FindExactField(O,Key);
  const FString P=AppendPointer(At,Key);
  if (!V) { return Fail(S,Codes::MissingRequiredField,P,TEXT("Missing object statistic.")); }
  if (V->Type==EJson::Number)
  {
   Out.bHasValue=true;
   return GrantValues::Int(V,P,0,MAX_int32,Out.Value,S);
  }
  TSharedPtr<FJsonObject> Special;FString Text;
  return RequireObject(V,P,Special,S)&&CheckAllowedKeys(*Special,{TEXT("special")},P,S)&&
   ReadRequiredString(*Special,TEXT("special"),P,Text,S)&&ReadInlines(Text,AppendPointer(P,TEXT("special")),Out.Special,S);
 }

 bool ReadTraits(const FJsonObject& O,const FString& At,FDnd5eObjectRecord& R,FReadState& S)
 {
  FString Type;
  if (!ReadRequiredString(O,TEXT("objectType"),At,Type,S)||!ReadOptionalBool(O,TEXT("isNpc"),At,R.bIsNpc,S)) { return false; }
  if (Type==TEXT("SW")) { R.Kind=EDnd5eObjectKind::SiegeWeapon; }
  else if (Type==TEXT("GEN")) { R.Kind=EDnd5eObjectKind::Generic; }
  else if (Type==TEXT("U")) { R.Kind=EDnd5eObjectKind::Other; }
  else { return Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(At,TEXT("objectType")),TEXT("Unknown object type.")); }
  const TArray<TSharedPtr<FJsonValue>>* Sizes=nullptr;
  if (!ReadRequiredArray(O,TEXT("size"),At,Sizes,S)) { return false; }
  const FString P=AppendPointer(At,TEXT("size"));
  if (Sizes->IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("An object needs a size.")); }
  for (int32 I=0;I<Sizes->Num();++I)
  {
   const FString Path=AppendPointer(P,FString::FromInt(I));FString Code;
   if (!GrantValues::Text((*Sizes)[I],Path,Code,S)) { return false; }
   if (Code==TEXT("V")&&Sizes->Num()==1) { R.bVariableSize=true;continue; }
   const auto Size=SizeFromCode(Code);
   if (Size==EDnd5eSize::Unspecified||R.Sizes.Contains(Size)) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Invalid or repeated object size.")); }
   R.Sizes.Add(Size);
  }
  for (const TCHAR* Key:{TEXT("str"),TEXT("dex"),TEXT("con"),TEXT("int"),TEXT("wis"),TEXT("cha")})
  {
   if (const auto V=FindExactField(O,Key))
   {
    auto& A=R.Abilities.AddDefaulted_GetRef();A.Ability=GrantValues::Ability(Key);
    if (!GrantValues::Int(V,AppendPointer(At,Key),1,30,A.Score,S)) { return false; }
   }
  }
  if (const auto V=FindExactField(O,TEXT("senses")))
  {
   const FString Path=AppendPointer(At,TEXT("senses"));const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
   if (!RequireArray(V,Path,Values,S)) { return false; }
   for (int32 I=0;I<Values->Num();++I)
   { if (!GrantValues::Text((*Values)[I],AppendPointer(Path,FString::FromInt(I)),R.Senses.AddDefaulted_GetRef(),S)) { return false; } }
  }
  return ReadStat(O,TEXT("ac"),At,R.ArmorClass,S)&&ReadStat(O,TEXT("hp"),At,R.HitPoints,S)&&ReadSpeeds(O,At,R.Speeds,S)&&
   ReadCreatureDefenseList(O,TEXT("vulnerable"),false,At,R.DamageVulnerabilities,S)&&
   ReadCreatureDefenseList(O,TEXT("resist"),false,At,R.DamageResistances,S)&&
   ReadCreatureDefenseList(O,TEXT("immune"),false,At,R.DamageImmunities,S)&&
   ReadCreatureDefenseList(O,TEXT("conditionImmune"),true,At,R.ConditionImmunities,S);
 }

 bool ReadBody(const FJsonObject& O,const TCHAR* Key,const FString& At,TArray<FDnd5eContentBlock>& Out,FReadState& S)
 {
  TSharedPtr<FJsonValue> V;const FString P=AppendPointer(At,Key);
  if (!ReadRequiredValue(O,Key,EJson::Array,At,V,S)||!ReadBlocks(V,P,Out,S)) { return false; }
  return !Out.IsEmpty()||Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected nonempty object content."));
 }

 bool ReadAction(const TSharedPtr<FJsonValue>& V,const FString& P,FDnd5eObjectAction& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;FString Kind,Name;
  if (!RequireObject(V,P,O,S)||!CheckAllowedKeys(*O,{TEXT("type"),TEXT("name"),TEXT("entries")},P,S)||
      !ReadRequiredString(*O,TEXT("type"),P,Kind,S)||!ReadRequiredString(*O,TEXT("name"),P,Name,S)||
      !ReadInlines(Name,AppendPointer(P,TEXT("name")),Out.Name,S)) { return false; }
  if (Kind==TEXT("entries")) { return ReadBody(*O,TEXT("entries"),P,Out.Description,S); }
  if (Kind!=TEXT("actions")) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(P,TEXT("type")),TEXT("Unsupported object action.")); }
  const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
  if (!ReadRequiredArray(*O,TEXT("entries"),P,Values,S)) { return false; }
  const FString Path=AppendPointer(P,TEXT("entries"));
  if (Values->Num()!=1) { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected one structured attack.")); }
  TSharedPtr<FJsonObject> Attack;FString Type,Mode;
  const FString A=AppendPointer(Path,TEXT("0"));
  if (!RequireObject((*Values)[0],A,Attack,S)||!CheckAllowedKeys(*Attack,{TEXT("type"),TEXT("attackType"),TEXT("attackEntries"),TEXT("hitEntries")},A,S)||
      !ReadRequiredString(*Attack,TEXT("type"),A,Type,S)||!ReadRequiredString(*Attack,TEXT("attackType"),A,Mode,S)) { return false; }
  if (Type!=TEXT("attack")) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(A,TEXT("type")),TEXT("Expected an attack.")); }
  if (Mode==TEXT("MW")) { Out.AttackMode=Dnd5e::Attack::Mode::Melee; }
  else if (Mode==TEXT("RW")) { Out.AttackMode=Dnd5e::Attack::Mode::Ranged; }
  else { return Fail(S,Codes::UnsupportedRequiredValue,AppendPointer(A,TEXT("attackType")),TEXT("Unknown weapon attack mode.")); }
  return ReadBody(*Attack,TEXT("attackEntries"),A,Out.AttackEntries,S)&&ReadBody(*Attack,TEXT("hitEntries"),A,Out.HitEntries,S);
 }

 bool Token(const FString& Name,const FString& Source,const FString& P,FDnd5eMediaReference& Out,FReadState& S)
 {
  const FString Path=TEXT("objects/tokens/")+Source+TEXT("/")+Name+TEXT(".webp");
  if (Name.Contains(TEXT("/"))||Source.Contains(TEXT("/"))||!Dnd5eMedia::IsDatasetRelativePath(Path))
  { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid local token name or source.")); }
  Out.Kind=EDnd5eMediaReferenceKind::DatasetRelative;Out.RelativePath=Path;return true;
 }

 bool TokenSelector(const TSharedPtr<FJsonValue>& V,const FString& P,FDnd5eMediaReference& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;FString Name,Source;
  return RequireObject(V,P,O,S)&&CheckAllowedKeys(*O,{TEXT("name"),TEXT("source")},P,S)&&ReadRequiredString(*O,TEXT("name"),P,Name,S)&&
   ReadRequiredString(*O,TEXT("source"),P,Source,S)&&Token(Name,Source,P,Out,S);
 }

 bool ReadMedia(const FJsonObject& O,const FString& At,FDnd5eObjectRecord& R,FReadState& S)
 {
  bool bHasToken=false;
  if (!ReadOptionalBool(O,TEXT("hasToken"),At,bHasToken,S)||!ReadOptionalBool(O,TEXT("tokenCustom"),At,R.bCustomToken,S)) { return false; }
  if (FindExactField(O,TEXT("tokenCredit"))&&!ReadRequiredString(O,TEXT("tokenCredit"),At,R.TokenCredit,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("token")))
  {
   if (!TokenSelector(V,AppendPointer(At,TEXT("token")),R.Token,S)) { return false; }
  }
  else if (bHasToken&&!Token(R.Identity.Name,R.Identity.SourceId,AppendPointer(At,TEXT("hasToken")),R.Token,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("altArt")))
  {
   const FString P=AppendPointer(At,TEXT("altArt"));const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
   if (!RequireArray(V,P,Values,S)) { return false; }
   if (Values->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Too many alternate tokens.")); }
   for (int32 I=0;I<Values->Num();++I)
   { if (!TokenSelector((*Values)[I],AppendPointer(P,FString::FromInt(I)),R.AlternateTokens.AddDefaulted_GetRef(),S)) { return false; } }
  }
  for (const TCHAR* Key:{TEXT("hasFluff"),TEXT("hasFluffImages")})
  {
   if (!FindExactField(O,Key)) { continue; }
   bool bFlag=false;if (!ReadOptionalBool(O,Key,At,bFlag,S)) { return false; }
   auto& Hint=FCString::Strcmp(Key,TEXT("hasFluff"))==0?R.SupplementaryTextHint:R.SupplementaryImagesHint;
   Hint=bFlag?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
  }
  return true;
 }

 bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eObjectRecord& R,FReadState& S)
 {
  auto& Origin=R.Header.Provenance[0];
  R.Header.DisplayName=R.Identity.Name;R.SourceRecordJson=Origin.AdditionalMetadataJson;
  if (!ReadSourceMemberships(O,At,Origin.Memberships,S)||!ReadTraits(O,At,R,S)||!ReadMedia(O,At,R,S)) { return false; }
  if (FindExactField(O,TEXT("entries"))&&!ReadBody(O,TEXT("entries"),At,R.Description,S)) { return false; }
  for (const TCHAR* Key:{TEXT("actionEntries"),TEXT("reprintedAs")})
  {
   const auto V=FindExactField(O,Key);if (!V) { continue; }
   const FString P=AppendPointer(At,Key);const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
   if (!RequireArray(V,P,Items,S)) { return false; }
   if (Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Object declaration limit exceeded.")); }
   for (int32 I=0;I<Items->Num();++I)
   {
    const FString Path=AppendPointer(P,FString::FromInt(I));
    if (FCString::Strcmp(Key,TEXT("actionEntries"))==0)
    {
     if (!ReadAction((*Items)[I],Path,R.Actions.AddDefaulted_GetRef(),S)) { return false; }
     continue;
    }
    FString Uid,Display;TArray<FString> Parts;
    if (!GrantValues::Text((*Items)[I],Path,Uid,S)) { return false; }
    Uid.ParseIntoArray(Parts,TEXT("|"),false);
    auto& Target=R.ReprintSelectors.AddDefaulted_GetRef();
    if (Parts.Num()!=2||!TryReadRecordSelector(TEXT("object"),Parts,Target,Display)||!Target.bHasSource)
    { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected an object name and publication.")); }
   }
  }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("size"),TEXT("objectType"),TEXT("ac"),TEXT("hp"),TEXT("isNpc"),
   TEXT("speed"),TEXT("str"),TEXT("dex"),TEXT("con"),TEXT("int"),TEXT("wis"),TEXT("cha"),TEXT("senses"),TEXT("vulnerable"),TEXT("resist"),TEXT("immune"),
   TEXT("conditionImmune"),TEXT("entries"),TEXT("actionEntries"),TEXT("token"),TEXT("hasToken"),TEXT("tokenCredit"),TEXT("tokenCustom"),TEXT("altArt"),
   TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("reprintedAs"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported primary object inheritance.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Objects.PreservedDeclaration"),P,TEXT("Unknown object declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonObjectReadResult FDnd5eJsonObjectReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eObjectRecord,FDnd5eJsonObjectReadResult,FDnd5eObjectCatalog>(
  Documents,{{TEXT("object"),TEXT("objectFluff"),Dnd5e::Category::Object}},TEXT("Dnd5e.Objects.InvalidInput"),
  Dnd5e::Objects::TryMakeId,Dnd5eJsonReader::Objects::ReadPrimary,true);
}
