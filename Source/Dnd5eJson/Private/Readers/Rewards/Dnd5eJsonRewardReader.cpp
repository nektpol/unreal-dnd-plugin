// Developed by Neko Creative Technologies
#include "Readers/Rewards/Dnd5eJsonRewardReader.h"
#include "Catalog/Rewards/Dnd5eRewardCatalog.h"
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace Dnd5eJsonReader::Rewards
{
 struct FSupplement
 {
  FDnd5eSupplementaryContent Content;
  FDnd5eRecordProvenance Origin;
 };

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

 bool ReadSupplement(const FJsonObject& O,const FString& At,FDnd5eSupplementaryContent& Content,FReadState& S)
 {
  if (!CheckAllowedKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("entries"),TEXT("images")},At,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("entries"));V&&!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Content.Entries,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("images"));V&&!ReadSupplementaryImages(V,AppendPointer(At,TEXT("images")),Content.Images,S)) { return false; }
  return true;
 }
}

FDnd5eJsonRewardReadResult FDnd5eJsonRewardReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::Rewards;
 FDnd5eJsonRewardReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty()||Documents.Num()>1024)
 {
  auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;
  D.Code=TEXT("Dnd5e.Rewards.InvalidInput");D.Message=TEXT("Supply 1 to 1024 documents.");return Result;
 }
 TArray<FDnd5eReward> Records;
 TMap<FDnd5eRecordId,FSupplement> Supplements;
 int64 Total=0;
 for (const auto& Document:Documents)
 {
  FReadState S{Document.Context,Document.JsonText,Result.Diagnostics,FString{}};
  Total+=Document.JsonText.Len();
  if (Total>67108864) { Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Reward document aggregate limit exceeded."));return Result; }
  TSharedPtr<FJsonValue> Root;TSharedPtr<FJsonObject> Object;
  if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),Object,S)||
      !CheckAllowedKeys(*Object,{TEXT("_meta"),TEXT("reward"),TEXT("rewardFluff")},TEXT(""),S)) { return Result; }
  bool bRecognized=false;
  for (const TCHAR* Field:{TEXT("reward"),TEXT("rewardFluff")})
  {
   const auto V=FindExactField(*Object,Field);
   if (!V) { continue; }
   bRecognized=true;
   const FString Path=AppendPointer(TEXT(""),Field);
   const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
   if (!RequireArray(V,Path,Rows,S)) { return Result; }
   if (Rows->Num()>100000-Records.Num()-Supplements.Num()) { Fail(S,Codes::ResourceLimitExceeded,Path,TEXT("Reward row limit exceeded."));return Result; }
   for (int32 I=0;I<Rows->Num();++I)
   {
    const auto& Row=(*Rows)[I];TSharedPtr<FJsonObject> O;
    const auto At=AppendPointer(Path,FString::FromInt(I));
    FDnd5eRecordSelector Identity;Identity.Category=Dnd5e::Category::Reward;Identity.bHasSource=true;
    FDnd5eRecordId Id;S.SourceId.Reset();
    if (!RequireObject(Row,At,O,S)||!ReadRequiredString(*O,TEXT("name"),At,Identity.Name,S)||!ReadRequiredString(*O,TEXT("source"),At,Identity.SourceId,S)) { return Result; }
    if (!Dnd5e::Rewards::TryMakeId(Document.Context.DatasetNamespace,Identity,Id))
    { Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid reward identity."));return Result; }
    S.SourceId=Identity.SourceId;
    FDnd5eRecordProvenance Origin;Origin.SourceId=S.SourceId;Origin.RelativeFilePath=Document.Context.RelativeFilePath;Origin.JsonPointer=At;
    if (!SerializeValue(Row,Origin.AdditionalMetadataJson,At,S)) { return Result; }
    if (const auto Page=FindExactField(*O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),Origin.Page,S)) { return Result; }
    if (FCString::Strcmp(Field,TEXT("rewardFluff"))==0)
    {
     if (Supplements.Contains(Id)) { Fail(S,Codes::InvalidFieldValue,At,TEXT("Duplicate reward supplement."));return Result; }
     auto& Extra=Supplements.Add(Id);Extra.Origin=MoveTemp(Origin);
     if (!ReadSupplement(*O,At,Extra.Content,S)) { return Result; }
    }
    else
    {
     auto& R=Records.AddDefaulted_GetRef();R.Identity=Identity;R.Header.RecordId=Id;R.Header.Provenance.Add(MoveTemp(Origin));
     if (!ReadPrimary(*O,At,R,S)) { return Result; }
    }
   }
  }
  if (!bRecognized) { Fail(S,Codes::MissingRequiredField,TEXT(""),TEXT("No reward arrays were selected."));return Result; }
 }
 int32 Attached=0;
 for (auto& Record:Records)
 {
  if (auto* Extra=Supplements.Find(Record.Header.RecordId))
  {
   Record.SupplementaryContent=MoveTemp(Extra->Content);
   Record.Header.Provenance.Add(MoveTemp(Extra->Origin));Record.bHasSupplementaryContent=true;++Attached;
  }
 }
 FDnd5eRewardCatalog Validation;TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);Result.SupplementsAttached=Attached;Result.UnmatchedSupplements=Supplements.Num()-Attached;
 Result.Status=EDnd5eJsonReadStatus::Success;return Result;
}
