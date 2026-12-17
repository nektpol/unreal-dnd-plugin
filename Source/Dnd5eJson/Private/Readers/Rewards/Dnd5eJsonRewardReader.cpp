// Developed by Neko Creative Technologies
#include "Readers/Rewards/Dnd5eJsonRewardReader.h"
#include "Catalog/Rewards/Dnd5eRewardCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace Dnd5eJsonReader::Rewards
{
 bool ReadLinks(const FJsonObject& O,const TCHAR* Field,const FString& At,bool bFacility,TArray<FDnd5eRecordSelector>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,Field);
  if (!V) { return true; }
  const FString Path=AppendPointer(At,Field);
  const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
  if (!RequireArray(V,Path,Items,S)) { return false; }
  if (Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,Path,TEXT("Reward link limit exceeded.")); }
  for (int32 I=0;I<Items->Num();++I)
  {
   const FString P=AppendPointer(Path,FString::FromInt(I));
   const auto& Item=(*Items)[I];
   FString Uid,Tag=bFacility?TEXT("facility"):TEXT("reward");
   if (!bFacility&&Item->Type==EJson::Object)
   {
    const auto& Link=*Item->AsObject();
    if (!CheckAllowedKeys(Link,{TEXT("tag"),TEXT("uid")},P,S)||!ReadRequiredString(Link,TEXT("tag"),P,Tag,S)||
        !ReadRequiredString(Link,TEXT("uid"),P,Uid,S)) { return false; }
   }
   else if (!GrantValues::Text(Item,P,Uid,S)) { return false; }
   TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);
   FDnd5eRecordSelector Target;FString Display;
   if (Parts.IsEmpty()||Parts.Num()>2||(!bFacility&&Parts.Num()!=2)||(Parts.Num()==2&&Parts[1].TrimStartAndEnd().IsEmpty())||
       !TryReadRecordSelector(Tag,Parts,Target,Display)||
       (!bFacility&&Target.Category!=Dnd5e::Category::Reward&&Target.Category!=Dnd5e::Category::Feat))
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid reward link or category.")); }
   Out.Add(MoveTemp(Target));
  }
  return true;
 }

 bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eReward& Out,FReadState& S)
 {
  Out.Header.DisplayName=Out.Identity.Name;
  auto& Origin=Out.Header.Provenance[0];
  Out.SourceRecordJson=Origin.AdditionalMetadataJson;
  if (!ReadRequiredString(O,TEXT("type"),At,Out.RewardType,S)||!ReadSourceMemberships(O,At,Origin.Memberships,S)||
      !ReadSourceCitations(O,TEXT("otherSources"),At,Out.OtherSources,S)) { return false; }
  if (FindExactField(O,TEXT("rarity"))&&!ReadRequiredString(O,TEXT("rarity"),At,Out.Rarity,S)) { return false; }
  TSharedPtr<FJsonValue> Entries;
  if (!ReadRequiredValue(O,TEXT("entries"),EJson::Array,At,Entries,S)||!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),Out.Description,S)) { return false; }
  if (const auto Spells=FindExactField(O,TEXT("additionalSpells")))
  {
   if (!ReadAdditionalSpells(Spells,AppendPointer(At,TEXT("additionalSpells")),Out.AdditionalSpells,S)) { return false; }
  }
  if (!ReadLinks(O,TEXT("seeAlsoFacility"),At,true,Out.Facilities,S)||!ReadLinks(O,TEXT("reprintedAs"),At,false,Out.ReprintSelectors,S)) { return false; }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("type"),TEXT("page"),TEXT("entries"),TEXT("rarity"),TEXT("otherSources"),
   TEXT("additionalSpells"),TEXT("seeAlsoFacility"),TEXT("reprintedAs"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Reward inheritance is not supported.")); }
   auto& X=Out.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Rewards.PreservedDeclaration"),P,TEXT("Unknown reward declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonRewardReadResult FDnd5eJsonRewardReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eReward,FDnd5eJsonRewardReadResult,FDnd5eRewardCatalog>(
  Documents,{{TEXT("reward"),TEXT("rewardFluff"),Dnd5e::Category::Reward}},TEXT("Dnd5e.Rewards.InvalidInput"),
  Dnd5e::Rewards::TryMakeId,Dnd5eJsonReader::Rewards::ReadPrimary);
}
