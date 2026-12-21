// Developed by Neko Creative Technologies
#include "Readers/Decks/Dnd5eJsonDeckInternal.h"

namespace Dnd5eJsonReader::Decks
{
 bool ReadCopy(const Value& V,const FString& At,FCopy& Copy,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("name"),TEXT("source"),TEXT("_mod"),TEXT("_preserve")},At,S)) { return false; }
  FDnd5eRecordSelector Parent;Parent.Category=Dnd5e::Category::Deck;Parent.bHasSource=true;
  if (!Text(*O,TEXT("name"),At,Parent.Name,S)||!Text(*O,TEXT("source"),At,Parent.SourceId,S)) { return false; }
  if (!Dnd5e::Decks::TryMakeId(S.Context.DatasetNamespace,Parent,Copy.Parent)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid deck copy parent.")); }
  if (const auto Flags=FindExactField(*O,TEXT("_preserve")))
  {
   const FString P=AppendPointer(At,TEXT("_preserve"));TSharedPtr<FJsonObject> Fields;
   if (!RequireObject(Flags,P,Fields,S)||!CheckAllowedKeys(*Fields,{TEXT("page"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024")},P,S)) { return false; }
   for (const auto& Key:GrantValues::Keys(*Fields))
   {
    bool bKeep=false;
    if (!ReadOptionalBool(*Fields,*Key,P,bKeep,S)) { return false; }
    if (bKeep) { Copy.Preserve.Add(Key); }
   }
  }
  const auto Mods=FindExactField(*O,TEXT("_mod"));if (!Mods) { return true; }
  const FString P=AppendPointer(At,TEXT("_mod")),Field=AppendPointer(P,TEXT("entries")),Path=AppendPointer(Field,TEXT("replace"));
  TSharedPtr<FJsonObject> Changes,Operation,Target;FString Mode;
  if (!RequireObject(Mods,P,Changes,S)||!CheckAllowedKeys(*Changes,{TEXT("entries")},P,S)||
      !RequireObject(FindExactField(*Changes,TEXT("entries")),Field,Operation,S)||
      !CheckAllowedKeys(*Operation,{TEXT("mode"),TEXT("replace"),TEXT("items")},Field,S)||!Text(*Operation,TEXT("mode"),Field,Mode,S)) { return false; }
  if (Mode!=TEXT("replaceArr")) { return Fail(S,Codes::UnsupportedRequiredValue,Field,TEXT("Expected indexed deck entry replacement.")); }
  if (!RequireObject(FindExactField(*Operation,TEXT("replace")),Path,Target,S)||!CheckAllowedKeys(*Target,{TEXT("index")},Path,S)||
      !GrantValues::Int(FindExactField(*Target,TEXT("index")),AppendPointer(Path,TEXT("index")),0,MAX_int32,Copy.Index,S)) { return false; }
  const auto Item=FindExactField(*Operation,TEXT("items"));
  if (!Item||Item->Type==EJson::Array) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(Field,TEXT("items")),TEXT("Supply one replacement entry.")); }
  return ReadContent(Item,AppendPointer(Field,TEXT("items")),Copy.Replacement,S);
 }

 bool ApplyCopies(TArray<Record>& Records,const TMap<FDnd5eRecordId,int32>& Ids,const TMap<int32,FCopy>& Copies,TArray<FDnd5eDiagnostic>& Issues)
 {
  TSet<int32> Finished;
  int64 Expanded=0;
  const auto Reject=[&](int32 Index,const TCHAR* Message)
  {
   const auto& Origin=Records[Index].Header.Provenance[0];
   auto& D=Issues.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.Decks.InvalidCopy");D.Message=Message;D.Severity=EDnd5eDiagnosticSeverity::Error;
   D.JsonPointer=AppendPointer(Origin.JsonPointer,TEXT("_copy"));D.RelativeFilePath=Origin.RelativeFilePath;return false;
  };
  for (int32 I=0;I<Records.Num();++I)
  {
   TArray<int32> Chain;int32 Current=I;
   while (const auto* Copy=Copies.Find(Current))
   {
    if (Finished.Contains(Current)) { break; }
    if (Chain.Contains(Current)||Chain.Num()>=32) { return Reject(Current,TEXT("Cyclic or excessively deep deck copy.")); }
    const int32* Parent=Ids.Find(Copy->Parent);
    if (!Parent) { return Reject(Current,TEXT("Missing deck copy source.")); }
    Chain.Add(Current);Current=*Parent;
   }
   while (!Chain.IsEmpty())
   {
    const int32 Index=Chain.Pop();const auto& Copy=Copies.FindChecked(Index);
    auto& R=Records[Index];const auto& Parent=Records[Ids.FindChecked(Copy.Parent)];
    if (Parent.Header.Provenance.Num()>32) { return Reject(Index,TEXT("Deck copy chain limit exceeded.")); }
    for (const auto& O:Parent.Header.Provenance) { Expanded+=O.AdditionalMetadataJson.Len(); }
    if (Expanded>67108864) { return Reject(Index,TEXT("Expanded deck copy budget exceeded.")); }
    auto& Origin=R.Header.Provenance[0];const auto& Base=Parent.Header.Provenance[0];
    if (!Copy.bHasPage&&Copy.Preserve.Contains(TEXT("page"))) { Origin.Page=Base.Page; }
    for (const auto& M:Base.Memberships)
    {
     if (Copy.Preserve.Contains(M.MembershipId.RightChop(FCString::Strlen(TEXT("5etools."))))&&!Origin.Memberships.ContainsByPredicate([&](const auto& X){return X.MembershipId==M.MembershipId;}))
     { Origin.Memberships.Add(M); }
    }
    R.Header.Provenance.Append(Parent.Header.Provenance);
    if (R.Cards.IsEmpty()) { R.Cards=Parent.Cards; }
    if (R.Spreads.IsEmpty()) { R.Spreads=Parent.Spreads; }
    if (!R.Back.Kind.IsValid()) { R.Back=Parent.Back; }
    if (R.CardArtHint==EDnd5eDataAvailability::Unknown) { R.CardArtHint=Parent.CardArtHint; }
    if (R.Description.IsEmpty()) { R.Description=Parent.Description; }
    if (Copy.Index!=INDEX_NONE)
    {
     if (!R.Description.IsValidIndex(Copy.Index)) { return Reject(Index,TEXT("Deck replacement index outside entries.")); }
     R.Description[Copy.Index]=Copy.Replacement;
    }
    Finished.Add(Index);
   }
  }
  return true;
 }
}
