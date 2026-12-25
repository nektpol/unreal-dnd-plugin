// Developed by Neko Creative Technologies
#include "Readers/CultsBoons/Dnd5eJsonCultBoonReader.h"
#include "Catalog/CultsBoons/Dnd5eCultBoonCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::CultsBoons
{
 using namespace PublicationFields;
 using Record=FDnd5eCultBoonRecord;
 using Kind=EDnd5eCultBoonKind;

 static bool ReadLabel(const FJsonObject& O,const TCHAR* Key,const FString& At,TArray<FDnd5eInlineContent>& Out,FReadState& S,bool bWrapped=true)
 {
  auto V=FindExactField(O,Key);if (!V) { return true; }
  FString P=AppendPointer(At,Key);
  if (bWrapped)
  {
   TSharedPtr<FJsonObject> Wrapper;
   if (!RequireObject(V,P,Wrapper,S)||!CheckAllowedKeys(*Wrapper,{TEXT("entry")},P,S)) { return false; }
   V=FindExactField(*Wrapper,TEXT("entry"));P=AppendPointer(P,TEXT("entry"));
  }
  FString Label;
  return GrantValues::Text(V,P,Label,S)&&ReadInlines(Label,P,Out,S);
 }

 static bool ReadReprints(const Value& V,const FString& At,Record& R,FReadState& S)
 {
  return Each(V,At,S,[&](const Value& Item,const FString& P)
  {
   if (R.Reprints.Num()>=1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Reprint limit exceeded.")); }
   auto& Link=R.Reprints.AddDefaulted_GetRef();
   FString Tag=R.Kind==Kind::Cult?TEXT("cult"):TEXT("boon");
   if (Item->Type==EJson::Object)
   {
    TSharedPtr<FJsonObject> O;
    if (!RequireObject(Item,P,O,S)||!CheckAllowedKeys(*O,{TEXT("tag"),TEXT("uid")},P,S)||
        !Text(*O,TEXT("tag"),P,Link.SourceTag,S)||!Text(*O,TEXT("uid"),P,Link.SourceUid,S)) { return false; }
    Tag=Link.SourceTag;
   }
   else if (!GrantValues::Text(Item,P,Link.SourceUid,S)) { return false; }
   TArray<FString> Parts;FString Display;
   Link.SourceUid.ParseIntoArray(Parts,TEXT("|"),false);
   if (Parts.Num()!=2||!TryReadRecordSelector(Tag,Parts,Link.Target,Display)||!Link.Target.bHasSource||
       !Dnd5e::CultsBoons::IsCategory(Link.Target.Category))
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a source-qualified cult or boon reprint.")); }
   return true;
  });
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,Record& R,FReadState& S)
 {
  auto& Origin=R.Header.Provenance[0];
  R.Header.DisplayName=R.Identity.Name;R.SourceRecordJson=Origin.AdditionalMetadataJson;
  const bool bCult=R.Identity.Category==Dnd5e::Category::Cult;
  R.Kind=bCult?Kind::Cult:Kind::Boon;
  if (!Text(O,TEXT("type"),At,R.Classification,S)||!ReadSourceMemberships(O,At,Origin.Memberships,S)||
      !ReadSourceCitations(O,TEXT("otherSources"),At,R.OtherSources,S)) { return false; }
  for (const TCHAR* Key:{TEXT("goal"),TEXT("cultists"),TEXT("abilityEntry")})
  {
   const bool bBoonField=FCString::Strcmp(Key,TEXT("abilityEntry"))==0;
   if (FindExactField(O,Key)&&bCult==bBoonField)
   { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,Key),TEXT("Field belongs to the other record kind.")); }
  }
  if (!ReadLabel(O,TEXT("goal"),At,R.Goal,S)||!ReadLabel(O,TEXT("cultists"),At,R.TypicalCultists,S)||
      !ReadLabel(O,TEXT("abilityEntry"),At,R.AbilityAdjustment,S,false)||!ReadLabel(O,TEXT("signatureSpells"),At,R.SignatureSpells,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("reprintedAs"));V&&!ReadReprints(V,AppendPointer(At,TEXT("reprintedAs")),R,S)) { return false; }
  Value Entries;
  if (!ReadRequiredValue(O,TEXT("entries"),EJson::Array,At,Entries,S)||!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),R.Description,S)) { return false; }
  if (R.Description.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("entries")),TEXT("Expected a description.")); }
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("type"),TEXT("entries"),TEXT("goal"),TEXT("cultists"),
   TEXT("abilityEntry"),TEXT("signatureSpells"),TEXT("otherSources"),TEXT("reprintedAs"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported cult or boon inheritance.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.CultsBoons.PreservedDeclaration"),P,TEXT("Unknown cult or boon field retained."));
  }
  return true;
 }

 // The two kinds share a 5etools page. Some tagged boon reprints point to records stored in the cult array.
 // Apply this only to explicit reprints, after all documents have been indexed.
 static void ResolveReprintKinds(TArray<Record>& Records,TArray<FDnd5eDiagnostic>& Issues)
 {
  using Dnd5e::CultsBoons::TryMakeId;
  TSet<FDnd5eRecordId> Ids;
  for (const auto& R:Records) { Ids.Add(R.Header.RecordId); }
  for (auto& R:Records)
  {
   const auto& Id=R.Header.RecordId;
   for (int32 I=0;I<R.Reprints.Num();++I)
   {
    auto& Link=R.Reprints[I];FDnd5eRecordId Key;
    if (Link.SourceTag!=TEXT("boon")||!TryMakeId(Id.DatasetNamespace,Link.Target,Key)||Ids.Contains(Key)) { continue; }
    auto Cult=Link.Target;Cult.Category=Dnd5e::Category::Cult;
    if (!TryMakeId(Id.DatasetNamespace,Cult,Key)||Key==Id||!Ids.Contains(Key)) { continue; }
    Link.Target=MoveTemp(Cult);
    const auto& Origin=R.Header.Provenance[0];
    auto& D=Issues.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.CultsBoons.ReprintCategory");D.Severity=EDnd5eDiagnosticSeverity::Info;
    D.RelativeFilePath=Origin.RelativeFilePath;D.JsonPointer=Origin.JsonPointer+FString::Printf(TEXT("/reprintedAs/%d/tag"),I);
    D.Message=TEXT("Kept the original boon tag and linked the exact cult name and publication.");
   }
  }
 }
}

FDnd5eJsonCultBoonReadResult FDnd5eJsonCultBoonReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonCultBoonReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 TArray<FDnd5eCultBoonRecord> Records;TMap<FDnd5eRecordId,Publications::FSupplement> Supplements;
 if (!Publications::ReadRows(Documents,{{TEXT("cult"),nullptr,Dnd5e::Category::Cult},{TEXT("boon"),nullptr,Dnd5e::Category::Boon}},
     TEXT("Dnd5e.CultsBoons.InvalidInput"),Dnd5e::CultsBoons::TryMakeId,CultsBoons::ReadPrimary,Records,Supplements,Result.Diagnostics)) { return Result; }
 CultsBoons::ResolveReprintKinds(Records,Result.Diagnostics);
 FDnd5eCultBoonCatalog Validation;TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);Result.Status=EDnd5eJsonReadStatus::Success;return Result;
}
