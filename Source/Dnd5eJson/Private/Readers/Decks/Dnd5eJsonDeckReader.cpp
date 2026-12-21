// Developed by Neko Creative Technologies
#include "Readers/Decks/Dnd5eJsonDeckReader.h"
#include "Readers/Decks/Dnd5eJsonDeckInternal.h"
#include "Catalog/Decks/Dnd5eDeckCatalog.h"

namespace Dnd5eJsonReader::Decks
{
 static bool Members(const Value& V,const FString& At,Record& R,FReadState& S)
 {
  return Each(V,At,S,[&](const Value& Item,const FString& P)
  {
   auto& Member=R.Cards.AddDefaulted_GetRef();FString Path=P;
   if (Item->Type==EJson::Object)
   {
    TSharedPtr<FJsonObject> O;
    if (!RequireObject(Item,P,O,S)||!CheckAllowedKeys(*O,{TEXT("uid"),TEXT("replacement"),TEXT("count")},P,S)||
        !Text(*O,TEXT("uid"),P,Member.SourceUid,S)||!ReadOptionalBool(*O,TEXT("replacement"),P,Member.bReplacement,S)) { return false; }
    if (const auto Count=FindExactField(*O,TEXT("count"));Count&&!GrantValues::Int(Count,AppendPointer(P,TEXT("count")),1,MAX_int32,Member.Count,S)) { return false; }
    Path=AppendPointer(P,TEXT("uid"));
   }
   else if (!GrantValues::Text(Item,P,Member.SourceUid,S)) { return false; }
   if (!CardUid(Member.SourceUid,Path,Member.Card,S)) { return false; }
   return Dnd5e::Decks::TryMakeId(S.Context.DatasetNamespace,Member.Card,Member.CardId)||
    Fail(S,Codes::InvalidFieldValue,Path,TEXT("Invalid card identity."));
  });
 }

 static bool Art(const FJsonObject& O,const TCHAR* Key,const FString& At,FDnd5eContentBlock& Block,FReadState& S)
 {
  const auto V=FindExactField(O,Key);if (!V) { return true; }
  const FString P=AppendPointer(At,Key);
  if (!ReadContent(V,P,Block,S)) { return false; }
  return Block.Kind==Dnd5e::Content::Block::Image||Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a supported card image."));
 }

 static bool ReadRow(const Value& Row,const FString& At,bool bCard,Record& R,FCopy& Copy,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;S.SourceId.Reset();
  R.Kind=bCard?Kind::Card:Kind::Deck;
  auto& Identity=R.Identity;Identity.bHasSource=true;Identity.Category=bCard?Dnd5e::Category::Card:Dnd5e::Category::Deck;
  if (!RequireObject(Row,At,O,S)||!Text(*O,TEXT("name"),At,Identity.Name,S)||!Text(*O,TEXT("source"),At,Identity.SourceId,S)) { return false; }
  if (bCard)
  {
   FDnd5eCardSelector Qualifier;
   if (!Text(*O,TEXT("set"),At,Qualifier.SetName,S)) { return false; }
   Identity.Qualifier=FInstancedStruct::Make<FDnd5eCardSelector>(MoveTemp(Qualifier));
  }
  if (!Dnd5e::Decks::TryMakeId(S.Context.DatasetNamespace,Identity,R.Header.RecordId))
  { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid deck or card identity.")); }
  S.SourceId=Identity.SourceId;R.Header.DisplayName=Identity.Name;
  auto& Origin=R.Header.Provenance.AddDefaulted_GetRef();Origin.SourceId=Identity.SourceId;
  Origin.RelativeFilePath=S.Context.RelativeFilePath;Origin.JsonPointer=At;
  if (!SerializeValue(Row,R.SourceRecordJson,At,S)||!ReadSourceMemberships(*O,At,Origin.Memberships,S)||
      !ReadSourceCitations(*O,TEXT("otherSources"),At,R.OtherSources,S)||!Strings(*O,TEXT("alias"),At,R.Header.Aliases,S)||
      !Art(*O,TEXT("back"),At,R.Back,S)) { return false; }
  Origin.AdditionalMetadataJson=R.SourceRecordJson;
  if (const auto Page=FindExactField(*O,TEXT("page")))
  {
   Copy.bHasPage=true;if (!ReadPage(Page,AppendPointer(At,TEXT("page")),Origin.Page,S)) { return false; }
  }
  if (const auto Entries=FindExactField(*O,TEXT("entries")))
  {
   if (!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),R.Description,S)) { return false; }
   if (R.Description.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("entries")),TEXT("Empty description.")); }
  }
  if (const auto Reprints=FindExactField(*O,TEXT("reprintedAs")))
  {
   if (!Each(Reprints,AppendPointer(At,TEXT("reprintedAs")),S,[&](const Value& V,const FString& P)
   {
    FString Uid,Display;TArray<FString> Parts;
    if (!GrantValues::Text(V,P,Uid,S)) { return false; }
    Uid.ParseIntoArray(Parts,TEXT("|"),false);auto& Target=R.ReprintSelectors.AddDefaulted_GetRef();
    return (Parts.Num()==(bCard?3:2)&&TryReadRecordSelector(bCard?TEXT("card"):TEXT("deck"),Parts,Target,Display)&&Target.bHasSource)||
     Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a source-qualified reprint."));
   })) { return false; }
  }
  if (bCard)
  {
   if ((FindExactField(*O,TEXT("suit"))&&!Text(*O,TEXT("suit"),At,R.Suit,S))||
       (FindExactField(*O,TEXT("valueName"))&&!Text(*O,TEXT("valueName"),At,R.ValueName,S))||!Art(*O,TEXT("face"),At,R.Face,S)) { return false; }
   if (const auto Rank=FindExactField(*O,TEXT("value"));Rank&&!GrantValues::Int(Rank,AppendPointer(At,TEXT("value")),0,MAX_int32,R.Value,S)) { return false; }
  }
  else
  {
   if (const auto Base=FindExactField(*O,TEXT("_copy"));Base&&!ReadCopy(Base,AppendPointer(At,TEXT("_copy")),Copy,S)) { return false; }
   const auto Cards=FindExactField(*O,TEXT("cards"));
   if (!Cards&&!Copy.Parent.Category.IsValid()) { return Fail(S,Codes::MissingRequiredField,AppendPointer(At,TEXT("cards")),TEXT("Missing deck cards.")); }
   if (Cards&&!Members(Cards,AppendPointer(At,TEXT("cards")),R,S)) { return false; }
   if (const auto Spreads=FindExactField(*O,TEXT("spreads"));Spreads&&!ReadSpreads(Spreads,AppendPointer(At,TEXT("spreads")),R.Spreads,S)) { return false; }
   if (FindExactField(*O,TEXT("hasCardArt")))
   {
    bool bArt=false;
    if (!ReadOptionalBool(*O,TEXT("hasCardArt"),At,bArt,S)) { return false; }
    R.CardArtHint=bArt?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
   }
  }
  static const TSet<FString> Common={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),
   TEXT("entries"),TEXT("back"),TEXT("otherSources"),TEXT("reprintedAs"),TEXT("alias")};
  static const TSet<FString> DeckFields={TEXT("_copy"),TEXT("cards"),TEXT("hasCardArt"),TEXT("spreads")};
  static const TSet<FString> CardFields={TEXT("set"),TEXT("face"),TEXT("suit"),TEXT("value"),TEXT("valueName")};
  for (const auto& Key:GrantValues::Keys(*O))
  {
   if (Common.Contains(Key)||(bCard?CardFields:DeckFields).Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_versions")||(bCard?DeckFields:CardFields).Contains(Key))
   { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Field is unsupported for this record kind.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(*O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Decks.PreservedDeclaration"),P,TEXT("Unknown declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonDeckReadResult FDnd5eJsonDeckReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::Decks;
 FDnd5eJsonDeckReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty()||Documents.Num()>1024)
 {
  auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Decks.InvalidInput");D.Severity=EDnd5eDiagnosticSeverity::Error;
  D.Message=TEXT("Supply 1 to 1024 documents.");return Result;
 }
 TArray<FDnd5eDeckRecord> Records;TMap<FDnd5eRecordId,int32> Ids;TMap<int32,FCopy> Copies;int64 Total=0;
 for (const auto& Document:Documents)
 {
  FReadState S{Document.Context,Document.JsonText,Result.Diagnostics,FString{}};
  Total+=Document.JsonText.Len();
  if (Total>67108864) { Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Deck input budget exceeded."));return Result; }
  TSharedPtr<FJsonValue> Root;TSharedPtr<FJsonObject> O;
  if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),O,S)||
      !CheckAllowedKeys(*O,{TEXT("_meta"),TEXT("deck"),TEXT("card")},TEXT(""),S)) { return Result; }
  bool bAny=false;
  for (const bool bCard:{false,true})
  {
   const TCHAR* Key=bCard?TEXT("card"):TEXT("deck");const auto V=FindExactField(*O,Key);if (!V) { continue; }
   bAny=true;const FString Path=AppendPointer(TEXT(""),Key);const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
   if (!RequireArray(V,Path,Rows,S)) { return Result; }
   if (Rows->Num()>100000-Records.Num()) { Fail(S,Codes::ResourceLimitExceeded,Path,TEXT("Deck row limit exceeded."));return Result; }
   for (int32 I=0;I<Rows->Num();++I)
   {
    const FString P=AppendPointer(Path,FString::FromInt(I));FCopy Copy;const int32 Index=Records.AddDefaulted();
    auto& R=Records[Index];
    if (!ReadRow((*Rows)[I],P,bCard,R,Copy,S)) { return Result; }
    if (Ids.Contains(R.Header.RecordId)) { Fail(S,Codes::InvalidFieldValue,P,TEXT("Duplicate deck or card."));return Result; }
    Ids.Add(R.Header.RecordId,Index);
    if (Copy.Parent.Category.IsValid()) { Copies.Add(Index,MoveTemp(Copy)); }
   }
  }
  if (!bAny) { Fail(S,Codes::MissingRequiredField,TEXT(""),TEXT("Expected deck or card rows."));return Result; }
 }
 FDnd5eDeckCatalog Validation;TArray<FDnd5eDiagnostic> Issues;
 if (!ApplyCopies(Records,Ids,Copies,Result.Diagnostics)) { return Result; }
 if (!Validation.ReplaceRecords(Records,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.Records=MoveTemp(Records);Result.Status=EDnd5eJsonReadStatus::Success;return Result;
}
