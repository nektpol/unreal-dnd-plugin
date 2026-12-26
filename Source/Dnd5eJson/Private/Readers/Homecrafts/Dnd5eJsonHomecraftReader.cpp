// Developed by Neko Creative Technologies
#include "Readers/Homecrafts/Dnd5eJsonHomecraftReader.h"
#include "Catalog/Homecrafts/Dnd5eHomecraftCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Homecrafts
{
 using namespace PublicationFields;

 static bool ReadDimension(const Value& V,const FString& At,FDnd5eHomecraftDimension& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;
  FString Literal;
  return RequireObject(V,At,O,S)&&CheckAllowedKeys(*O,{TEXT("mm"),TEXT("entry")},At,S)&&
   ReadRequiredInteger(*O,TEXT("mm"),At,1,MAX_int32,Out.Millimeters,Literal,S)&&Text(*O,TEXT("entry"),At,Out.Display,S);
 }

 static bool ReadHooks(const Value& Items,const FString& At,FDnd5eHomecraftRecord& R,FReadState& S)
 {
  return Each(Items,At,S,[&](const Value& V,const FString& P)
  {
   const auto AddDiameter=[&](const Value& Item,const FString& Path)
   {
    double Diameter=0;
    if (!Item||Item->Type!=EJson::Number||!Item->TryGetNumber(Diameter)||!FMath::IsFinite(Diameter)||Diameter<=0)
    { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected a positive crochet hook diameter in millimeters.")); }
    R.Hooks.Last().Millimeters.Add(Diameter);
    return true;
   };
   if (V&&V->Type==EJson::Object)
   {
    TSharedPtr<FJsonObject> O;
    auto& Group=R.Hooks.AddDefaulted_GetRef();
    return RequireObject(V,P,O,S)&&CheckAllowedKeys(*O,{TEXT("name"),TEXT("hooks")},P,S)&&Text(*O,TEXT("name"),P,Group.Name,S)&&
     Each(FindExactField(*O,TEXT("hooks")),AppendPointer(P,TEXT("hooks")),S,AddDiameter);
   }
   if (R.Hooks.IsEmpty()||!R.Hooks.Last().Name.IsEmpty()) { R.Hooks.AddDefaulted(); }
   return AddDiameter(V,P);
  });
 }

 static bool ReadLinks(const FJsonObject& O,const TCHAR* Key,const FString& Tag,const FString& At,TArray<FDnd5eRecordSelector>& Out,FReadState& S)
 {
  const auto Links=FindExactField(O,Key);
  if (!Links) { return true; }
  return Each(Links,AppendPointer(At,Key),S,[&](const Value& V,const FString& P)
  {
   FString Uid,Label;
   if (!GrantValues::Text(V,P,Uid,S)) { return false; }
   TArray<FString> Parts;
   Uid.ParseIntoArray(Parts,TEXT("|"),false);
   if (Parts.Num()!=2||!TryReadRecordSelector(Tag,Parts,Out.AddDefaulted_GetRef(),Label)||!Out.Last().bHasSource)
   { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a related name and publication.")); }
   return true;
  });
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,FDnd5eHomecraftRecord& R,FReadState& S)
 {
  auto& Origin=R.Header.Provenance[0];
  R.Header.DisplayName=R.Identity.Name;
  R.SourceRecordJson=Origin.AdditionalMetadataJson;
  FString Level;
  if (!ReadSourceMemberships(O,At,Origin.Memberships,S)||!ReadSourceCitations(O,TEXT("otherSources"),At,R.OtherSources,S)||
      !Strings(O,TEXT("designers"),At,R.Designers,S)||!Text(O,TEXT("patternType"),At,R.PatternType,S)||!Text(O,TEXT("level"),At,Level,S)) { return false; }
  if (R.Designers.IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("designers")),TEXT("Expected pattern designers.")); }
  if (Level==TEXT("B")) { R.Level=EDnd5eHomecraftLevel::Beginner; }
  else if (Level==TEXT("I")) { R.Level=EDnd5eHomecraftLevel::Intermediate; }
  else if (Level==TEXT("A")) { R.Level=EDnd5eHomecraftLevel::Advanced; }
  else { return Fail(S,Codes::InvalidFieldValue,AppendPointer(At,TEXT("level")),TEXT("Unknown crochet level.")); }
  if (FindExactField(O,TEXT("sizeNote"))&&!Text(O,TEXT("sizeNote"),At,R.SizeNote,S)) { return false; }
  const auto Sizes=FindExactField(O,TEXT("size"));
  if (Sizes&&!Each(Sizes,AppendPointer(At,TEXT("size")),S,[&](const Value& V,const FString& P)
  {
   TSharedPtr<FJsonObject> Size;
   auto& Group=R.Sizes.AddDefaulted_GetRef();
   if (!RequireObject(V,P,Size,S)||!CheckAllowedKeys(*Size,{TEXT("name"),TEXT("width"),TEXT("height")},P,S)||
       (FindExactField(*Size,TEXT("name"))&&!Text(*Size,TEXT("name"),P,Group.Name,S))||
       !ReadDimension(FindExactField(*Size,TEXT("width")),AppendPointer(P,TEXT("width")),Group.Width,S)) { return false; }
   const auto Height=FindExactField(*Size,TEXT("height"));
   return !Height||ReadDimension(Height,AppendPointer(P,TEXT("height")),Group.Height,S);
  })) { return false; }
  if (!ReadHooks(FindExactField(O,TEXT("hooks")),AppendPointer(At,TEXT("hooks")),R,S)||
      !ReadLinks(O,TEXT("seeAlsoItem"),TEXT("item"),At,R.RelatedItems,S)||
      !ReadLinks(O,TEXT("seeAlsoCreature"),TEXT("creature"),At,R.RelatedCreatures,S)) { return false; }

  const auto Section=[&](const TCHAR* Key,TArray<FDnd5eContentBlock>& Blocks,bool bRequired=false)
  {
   const auto Items=FindExactField(O,Key);
   if (!Items&&!bRequired) { return true; }
   const FString P=AppendPointer(At,Key);
   if (!Items||Items->Type!=EJson::Array) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected a pattern section array.")); }
   if (!ReadBlocks(Items,P,Blocks,S)) { return false; }
   return !Blocks.IsEmpty()||Fail(S,Codes::InvalidFieldValue,P,TEXT("Empty pattern section."));
  };
  if (!Section(TEXT("yarn"),R.Yarn,true)||
      !Section(TEXT("notions"),R.Notions)||
      !Section(TEXT("gauge"),R.Gauge,true)||
      !Section(TEXT("abbreviations"),R.Abbreviations)||
      !Section(TEXT("stitches"),R.Stitches)||
      !Section(TEXT("notes"),R.Notes)||
      !Section(TEXT("instructions"),R.Instructions,true)||
      !Section(TEXT("finishing"),R.Finishing)) { return false; }
  for (const TCHAR* Key:{TEXT("hasFluff"),TEXT("hasFluffImages")})
  {
   if (!FindExactField(O,Key)) { continue; }
   bool bFlag=false;if (!ReadOptionalBool(O,Key,At,bFlag,S)) { return false; }
   auto& Hint=FCString::Strcmp(Key,TEXT("hasFluff"))==0?R.SupplementaryTextHint:R.SupplementaryImagesHint;
   Hint=bFlag?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
  }
  static const TSet<FString> Known={
   TEXT("name"),TEXT("source"),TEXT("page"),TEXT("designers"),TEXT("level"),
   TEXT("patternType"),TEXT("size"),TEXT("yarn"),TEXT("hooks"),TEXT("notions"),
   TEXT("gauge"),TEXT("notes"),TEXT("instructions"),TEXT("seeAlsoItem"),TEXT("hasFluff"),
   TEXT("hasFluffImages"),TEXT("seeAlsoCreature"),TEXT("stitches"),TEXT("abbreviations"),TEXT("sizeNote"),
   TEXT("finishing"),TEXT("otherSources")};
  for (const auto& Key:GrantValues::Keys(O))
  {
   if (Known.Contains(Key)) { continue; }
   const FString P=AppendPointer(At,Key);
   if (Key==TEXT("_copy")||Key==TEXT("_versions")) { return Fail(S,Codes::UnsupportedRequiredValue,P,TEXT("Unsupported primary homecraft inheritance.")); }
   auto& X=R.PreservedFields.AddDefaulted_GetRef();X.Field=Key;X.Metadata=MakeContentMetadata(P,S);
   if (!SerializeValue(FindExactField(O,*Key),X.SourceJson,P,S)) { return false; }
   AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Homecrafts.PreservedDeclaration"),P,TEXT("Unknown homecraft declaration retained."));
  }
  return true;
 }
}

FDnd5eJsonHomecraftReadResult FDnd5eJsonHomecraftReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 return Dnd5eJsonReader::Publications::Read<FDnd5eHomecraftRecord,FDnd5eJsonHomecraftReadResult,FDnd5eHomecraftCatalog>(
  Documents,{{TEXT("crochetPattern"),TEXT("crochetPatternFluff"),Dnd5e::Category::Homecraft}},TEXT("Dnd5e.Homecrafts.InvalidInput"),
  Dnd5e::Homecrafts::TryMakeId,Dnd5eJsonReader::Homecrafts::ReadPrimary,true);
}
