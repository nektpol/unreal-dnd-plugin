// Developed by Neko Creative Technologies
#include "Readers/Decks/Dnd5eJsonDeckInternal.h"

namespace Dnd5eJsonReader::Decks
{
 static bool Outcomes(const FJsonObject& O,const FString& At,TArray<FDnd5eDeckOutcome>& Out,FReadState& S)
 {
  const auto V=FindExactField(O,TEXT("outcomes"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("outcomes"));TSharedPtr<FJsonObject> Kinds;
  if (!RequireObject(V,P,Kinds,S)||!CheckAllowedKeys(*Kinds,{TEXT("book"),TEXT("adventure")},P,S)) { return false; }
  for (const auto& Family:GrantValues::Keys(*Kinds))
  {
   const FString Path=AppendPointer(P,Family);TSharedPtr<FJsonObject> Documents;
   if (!RequireObject(FindExactField(*Kinds,*Family),Path,Documents,S)) { return false; }
   for (const auto& Key:GrantValues::Keys(*Documents))
   {
    const FString Location=AppendPointer(Path,Key);TSharedPtr<FJsonObject> Targets;
    if (!IsValidIdentityText(Key)) { return Fail(S,Codes::InvalidFieldValue,Location,TEXT("Invalid document ID.")); }
    if (!RequireObject(FindExactField(*Documents,*Key),Location,Targets,S)) { return false; }
    for (const auto& Uid:GrantValues::Keys(*Targets))
    {
     if (Out.Num()>=10000) { return Fail(S,Codes::ResourceLimitExceeded,Location,TEXT("Too many card outcomes.")); }
     auto& Row=Out.AddDefaulted_GetRef();Row.DocumentId=Key;
     Row.DocumentKind=Family==TEXT("book")?Dnd5e::Document::Kind::Book:Dnd5e::Document::Kind::Adventure;
     if (!CardUid(Uid,AppendPointer(Location,Uid),Row.Card,S)||!Text(*Targets,*Uid,Location,Row.AnchorId,S)) { return false; }
    }
   }
  }
  return !Out.IsEmpty()||Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected at least one card outcome."));
 }

 static bool Links(const FJsonObject& O,const FString& At,const TCHAR* Key,const TCHAR* Tag,FDnd5eDeckSpread& Spread,FReadState& S)
 {
  const auto V=FindExactField(O,Key);if (!V) { return true; }
  return Each(V,AppendPointer(At,Key),S,[&](const Value& Item,const FString& P)
  {
   FString Uid;if (!GrantValues::Text(Item,P,Uid,S)) { return false; }
   TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);
   TArray<FDnd5eInlineContent> Parsed;bool bHandled=false;
   if (!ReadDestination(Tag,Parts,Uid,P,Parsed,S,0,bHandled)) { return false; }
   const auto* Link=Parsed.Num()==1?Parsed[0].Payload.GetPtr<FDnd5eDocumentLinkContent>():nullptr;
   if (!Link) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid document header link.")); }
   Spread.SeeAlso.Add(*Link);return true;
  });
 }

 bool ReadSpreads(const Value& V,const FString& At,TArray<FDnd5eDeckSpread>& Out,FReadState& S)
 {
  return Each(V,At,S,[&](const Value& Row,const FString& P)
  {
   TSharedPtr<FJsonObject> O;
   if (!RequireObject(Row,P,O,S)||!CheckAllowedKeys(*O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("entries"),TEXT("positions"),
       TEXT("seeAlsoBookHeader"),TEXT("seeAlsoAdventureHeader"),TEXT("outcomes")},P,S)) { return false; }
   auto& Spread=Out.AddDefaulted_GetRef();auto& Origin=Spread.Origin;
   Origin.RelativeFilePath=S.Context.RelativeFilePath;Origin.JsonPointer=P;
   if (!Text(*O,TEXT("name"),P,Spread.Name,S)||!Text(*O,TEXT("source"),P,Origin.SourceId,S)) { return false; }
   TGuardValue<FString> Guard(S.SourceId,Origin.SourceId);
   if (const auto Page=FindExactField(*O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(P,TEXT("page")),Origin.Page,S)) { return false; }
   if (!ReadBlocks(FindExactField(*O,TEXT("entries")),AppendPointer(P,TEXT("entries")),Spread.Description,S)||
       !Links(*O,P,TEXT("seeAlsoBookHeader"),TEXT("book"),Spread,S)||!Links(*O,P,TEXT("seeAlsoAdventureHeader"),TEXT("adventure"),Spread,S)||
       !Outcomes(*O,P,Spread.Outcomes,S)) { return false; }
   return Each(FindExactField(*O,TEXT("positions")),AppendPointer(P,TEXT("positions")),S,[&](const Value& Item,const FString& Path)
   {
    TSharedPtr<FJsonObject> Place;auto& Position=Spread.Positions.AddDefaulted_GetRef();
    if (!RequireObject(Item,Path,Place,S)||!CheckAllowedKeys(*Place,{TEXT("name"),TEXT("entries"),TEXT("suits"),TEXT("outcomes")},Path,S)) { return false; }
    if (FindExactField(*Place,TEXT("name"))&&!Text(*Place,TEXT("name"),Path,Position.Name,S)) { return false; }
    return Strings(*Place,TEXT("suits"),Path,Position.Suits,S)&&Outcomes(*Place,Path,Position.Outcomes,S)&&
     ReadBlocks(FindExactField(*Place,TEXT("entries")),AppendPointer(Path,TEXT("entries")),Position.Description,S);
   });
  });
 }
}
