#include "Readers/Origins/Dnd5eJsonOriginReader.h"
#include "Readers/Origins/Dnd5eJsonOriginValues.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"
#include "Readers/Grants/Dnd5eJsonDeclarationModifiers.h"
#include "Catalog/Origins/Dnd5eOriginCatalog.h"

namespace Dnd5eJsonReader::Origins
{
 using FValue=TSharedPtr<FJsonValue>;
 using FObject=TSharedPtr<FJsonObject>;
 struct FRow
 {
  const FDnd5eJsonDocument* Document=nullptr;
  FString Pointer,SubName,ParentName,ParentSource;
  FGameplayTag Category;
  bool bFluff=false,bSub=false,bVersion=false,bUsed=false;
  FObject Original,Assembled;
  FDnd5eRecordSelector Identity;
  FDnd5eRecordId Id,ParentId,VersionParent;
  FString VersionDeclarationJson;
  TArray<FDnd5eRecordProvenance> Origins;
  FReadFieldOrigins FieldOrigins;
  int32 Visit=0,CopyIndex=INDEX_NONE;
 };
 struct FKind { const TCHAR* Field; FGameplayTag Category; bool bFluff=false,bSub=false; };
 FString QualifiedName(const FString& Base,const FString& Sub)
 {
  if (Sub.IsEmpty()) { return Base; }
  if (Base.EndsWith(TEXT(")"))&&Base.Contains(TEXT("("))) { return Base.LeftChop(1)+TEXT("; ")+Sub+TEXT(")"); }
  return Base+TEXT(" (")+Sub+TEXT(")");
 }
 bool Identity(const FJsonObject& O,const FString& At,FRow& R,FReadState& S)
 {
  auto& I=R.Identity;I.Category=R.Category;I.bHasSource=true;
  if (!ReadRequiredString(O,TEXT("source"),At,I.SourceId,S)) { return false; }
  if (R.bSub)
  {
   const auto Copy=FindExactField(O,TEXT("_copy"));
   const auto& Parent=(!FindExactField(O,TEXT("raceName"))&&!FindExactField(O,TEXT("raceSource"))&&Copy&&Copy->Type==EJson::Object)?*Copy->AsObject():O;
   if (!ReadRequiredString(Parent,TEXT("raceName"),At,R.ParentName,S)||!ReadRequiredString(Parent,TEXT("raceSource"),At,R.ParentSource,S)) { return false; }
   if (FindExactField(O,TEXT("name"))&&!ReadRequiredString(O,TEXT("name"),At,R.SubName,S)) { return false; }
   I.Name=QualifiedName(R.ParentName,R.SubName);
   FDnd5eRecordSelector Base=I;Base.Name=R.ParentName;Base.SourceId=R.ParentSource;
   if (!Dnd5e::Origins::TryMakeId(R.Document->Context.DatasetNamespace,Base,R.ParentId)) { return false; }
  }
  else if (!ReadRequiredString(O,TEXT("name"),At,I.Name,S)) { return false; }
  return Dnd5e::Origins::TryMakeId(R.Document->Context.DatasetNamespace,I,R.Id);
 }
 FString Key(const FDnd5eRecordId& Id,bool bFluff=false,bool bSub=false)
 { return Id.DatasetNamespace+TEXT("\n")+Id.Category.ToString()+TEXT("\n")+Id.SourceKey+(bFluff?TEXT("\nfluff"):bSub?TEXT("\nsub"):TEXT("\nrecord")); }

 // Rebuild nested containers so a substitution never changes its siblings or the input.
 bool Transform(FValue& V,TFunctionRef<bool(FString&)> Change,int32 Depth=0)
 {
  if (!V||Depth>96) { return false; }
  if (V->Type==EJson::String)
  {
   FString T=V->AsString();if (!Change(T)) { return false; }
   if (!T.Equals(V->AsString(),ESearchCase::CaseSensitive)) { V=MakeShared<FJsonValueString>(T); }
  }
  else if (V->Type==EJson::Array)
  {
   auto A=V->AsArray();for (auto& X:A) { if (!Transform(X,Change,Depth+1)) { return false; } }
   V=MakeShared<FJsonValueArray>(A);
  }
  else if (V->Type==EJson::Object)
  {
   auto O=MakeShared<FJsonObject>();O->Values=V->AsObject()->Values;
   for (auto& Pair:O->Values) { if (!Transform(Pair.Value,Change,Depth+1)) { return false; } }
   V=MakeShared<FJsonValueObject>(O);
  }
  return true;
 }
 bool ApplyMods(FRow& R,const FObject& O,const FString& At,FReadState& S)
 {
  const auto V=FindExactField(*O,TEXT("_mod"));if (!V) { return true; }
  const FString P=AppendPointer(At,TEXT("_mod"));FObject Mod;
  if (!RequireObject(V,P,Mod,S)||!CheckAllowedKeys(*Mod,{TEXT("entries"),TEXT("images")},P,S)) { return false; }
  for (const auto& Field:GrantValues::Keys(*Mod))
  {
   const auto X=FindExactField(*Mod,*Field);const FString Q=AppendPointer(P,Field);
   const auto Ops=X->Type==EJson::Array?X->AsArray():TArray<FValue>{X};
   if (Ops.Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,Q,TEXT("Too many copy operations.")); }
   for (const auto& Op:Ops)
   {
    FObject Action;FString Mode;
    if (!RequireObject(Op,Q,Action,S)||!ReadRequiredString(*Action,TEXT("mode"),Q,Mode,S)) { return false; }
    if (Mode==TEXT("replaceTxt"))
    {
     FString From,To,Flags;auto Entries=FindExactField(*R.Assembled,*Field);
     if (!Entries||Field!=TEXT("entries")||!CheckAllowedKeys(*Action,{TEXT("mode"),TEXT("replace"),TEXT("with"),TEXT("flags")},Q,S)||
      !ReadRequiredString(*Action,TEXT("replace"),Q,From,S)||!ReadRequiredString(*Action,TEXT("with"),Q,To,S)||!ReadRequiredString(*Action,TEXT("flags"),Q,Flags,S)||
      Flags!=TEXT("i")||From.IsEmpty()||To.Len()>1024||!Transform(Entries,[&](FString& Text)
      {
       if (Text.Len()>1048576||int64(Text.Len()/From.Len())*To.Len()>16777216) { return false; }
       Text.ReplaceInline(*From,*To,ESearchCase::IgnoreCase);return true;
      })) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Invalid literal copy substitution.")); }
     R.Assembled->SetField(Field,Entries);
    }
    else if (!ApplyDeclarationArrayOperation(*R.Assembled,Field,Op,Q,S)) { return false; }
   }
   FReadFieldOrigin Origin;Origin.LogicalPointer=AppendPointer(R.Pointer,Field);Origin.InputPointer=Q;
   Origin.RelativeFilePath=R.Document->Context.RelativeFilePath;Origin.SourceId=R.Identity.SourceId;Origin.bExactSubtree=false;
   R.FieldOrigins.Fields.Add(Origin.LogicalPointer,Origin);
  }
  return true;
 }
 void Overlay(FRow& R,const FJsonObject& Source)
 {
  for (const auto& Field:GrantValues::Keys(Source))
  {
   if (Field==TEXT("_copy")||(R.bVersion&&(Field==TEXT("_mod")||Field==TEXT("_variables")))) { continue; }
   const auto V=FindExactField(Source,*Field);
   if (V->Type==EJson::Null&&(R.bVersion||R.bSub||R.CopyIndex!=INDEX_NONE)) { R.Assembled->RemoveField(Field);continue; }
   R.Assembled->SetField(Field,V);
   FReadFieldOrigin Origin;Origin.LogicalPointer=AppendPointer(R.Pointer,Field);Origin.InputPointer=Origin.LogicalPointer;
   Origin.SourceId=R.Identity.SourceId;Origin.RelativeFilePath=R.Document->Context.RelativeFilePath;Origin.bExactSubtree=!R.bVersion;
   R.FieldOrigins.Fields.Add(Origin.LogicalPointer,Origin);
  }
 }
 void Inherit(FRow& R,const FRow& Base,const FObject& Preserve=nullptr)
 {
  R.Assembled=MakeShared<FJsonObject>();R.Assembled->Values=Base.Assembled->Values;R.Origins=Base.Origins;
  R.Assembled->RemoveField(TEXT("_versions"));
  if (!R.bVersion) for (const TCHAR* Field:{TEXT("page"),TEXT("otherSources"),TEXT("additionalSources"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("reprintedAs"),TEXT("hasFluff"),TEXT("hasFluffImages")})
  {
   const auto Keep=Preserve?FindExactField(*Preserve,Field):nullptr;
   if (!Keep||Keep->Type!=EJson::Boolean||!Keep->AsBool()) { R.Assembled->RemoveField(Field); }
  }
  R.FieldOrigins.RowPrefix=R.Pointer+TEXT("/");
  for (const auto& Pair:Base.FieldOrigins.Fields)
  {
   auto Origin=Pair.Value;Origin.LogicalPointer=R.Pointer+Pair.Key.Mid(Base.Pointer.Len());R.FieldOrigins.Fields.Add(Origin.LogicalPointer,Origin);
  }
 }
 bool ResolveRaw(FRow& R,TArray<FRow>& Rows,const TMap<FString,int32>& Indices,TArray<FDnd5eDiagnostic>& Issues,int32 Depth)
 {
  if (R.Visit==2) { return true; }
  FReadState S{R.Document->Context,R.Document->JsonText,Issues,R.Identity.SourceId};
  if (R.Visit==1||Depth>64) { return Fail(S,Codes::ResourceLimitExceeded,R.Pointer,TEXT("Cyclic or excessive origin copy chain.")); }
  R.Visit=1;R.Assembled=MakeShared<FJsonObject>();R.FieldOrigins.RowPrefix=R.Pointer+TEXT("/");
  FObject Copy;const FString At=AppendPointer(R.Pointer,TEXT("_copy"));
  if (const auto V=FindExactField(*R.Original,TEXT("_copy")))
  {
   FRow Target;Target.Category=R.Category;Target.Document=R.Document;Target.bSub=R.bSub;
   if (!RequireObject(V,At,Copy,S)||!CheckAllowedKeys(*Copy,{TEXT("name"),TEXT("source"),TEXT("raceName"),TEXT("raceSource"),TEXT("_mod"),TEXT("_preserve")},At,S)||!Identity(*Copy,At,Target,S)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid copy identity.")); }
   const auto* Found=Indices.Find(Key(Target.Id,R.bFluff,R.bSub));
   if (!Found) { return Fail(S,Codes::UnresolvedReference,At,TEXT("Missing origin copy target.")); }
   R.CopyIndex=*Found;auto& Base=Rows[*Found];Base.bUsed=true;
   if (!ResolveRaw(Base,Rows,Indices,Issues,Depth+1)) { return false; }
   FObject Preserve;
   if (const auto X=FindExactField(*Copy,TEXT("_preserve"))) { if (!RequireObject(X,At,Preserve,S)) { return false; } }
   Inherit(R,Base,Preserve);
  }
  Overlay(R,*R.Original);
  if (Copy&&!ApplyMods(R,Copy,At,S)) { return false; }
  auto& Origin=R.Origins.InsertDefaulted_GetRef(0);Origin.SourceId=R.Identity.SourceId;Origin.JsonPointer=R.Pointer;Origin.RelativeFilePath=R.Document->Context.RelativeFilePath;
  if (!SerializeValue(MakeShared<FJsonValueObject>(R.Original),Origin.AdditionalMetadataJson,R.Pointer,S)) { return false; }
  R.Visit=2;return true;
 }
 bool MergeSubspecies(FRow& R,const FRow& Base,FReadState& S)
 {
  const auto Child=R.Assembled;auto OwnOrigins=MoveTemp(R.Origins);auto Fields=MoveTemp(R.FieldOrigins.Fields);
  Inherit(R,Base);OwnOrigins.Append(R.Origins);R.Origins=MoveTemp(OwnOrigins);
  FObject Overwrite;
  if (const auto V=FindExactField(*Child,TEXT("overwrite")))
  {
   if (!RequireObject(V,R.Pointer,Overwrite,S)||!CheckAllowedKeys(*Overwrite,{TEXT("ability"),TEXT("skillProficiencies"),TEXT("traitTags"),TEXT("languageProficiencies")},R.Pointer,S)) { return false; }
  }
  for (const auto& K:GrantValues::Keys(*Child))
  {
   const auto Item=FindExactField(*Child,*K),Old=FindExactField(*R.Assembled,*K);const FString At=AppendPointer(R.Pointer,K);
   bool Override=false;if (Overwrite&&!ReadOptionalBool(*Overwrite,*K,R.Pointer,Override,S)) { return false; }
   if (auto* F=Fields.Find(At)) { R.FieldOrigins.Fields.Add(At,*F); }
   if (!Old||Override||(K!=TEXT("entries")&&K!=TEXT("ability")&&K!=TEXT("skillProficiencies")&&K!=TEXT("traitTags")&&K!=TEXT("languageProficiencies")))
   { R.Assembled->SetField(K,Item);continue; }
   if (Item->Type!=EJson::Array||Old->Type!=EJson::Array) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected mergeable arrays.")); }
   auto A=Old->AsArray();const auto& B=Item->AsArray();
   if (K==TEXT("entries"))
   {
    for (const auto& X:B)
    {
     FString Replace;const auto Data=X->Type==EJson::Object?FindExactField(*X->AsObject(),TEXT("data")):nullptr;
     if (Data&&Data->Type==EJson::Object&&FindExactField(*Data->AsObject(),TEXT("overwrite"))&&!ReadRequiredString(*Data->AsObject(),TEXT("overwrite"),At,Replace,S)) { return false; }
     const int32 Index=Replace.IsEmpty()?INDEX_NONE:A.IndexOfByPredicate([&](const FValue& Entry)
     { FString Name;return Entry->Type==EJson::Object&&Entry->AsObject()->TryGetStringField(TEXT("name"),Name)&&Name.TrimStartAndEnd().Equals(Replace.TrimStartAndEnd(),ESearchCase::IgnoreCase); });
     if (Index==INDEX_NONE) { A.Add(X); }else { A[Index]=X; }
    }
   }
   else if (K==TEXT("ability")||K==TEXT("skillProficiencies"))
   {
    if (A.Num()!=B.Num()||(K==TEXT("skillProficiencies")&&A.Num()!=1)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Incompatible parent and child grant alternatives.")); }
    for (int32 I=0;I<A.Num();++I)
    {
     FObject Left,Right;if (!RequireObject(A[I],At,Left,S)||!RequireObject(B[I],At,Right,S)) { return false; }
     auto Combined=MakeShared<FJsonObject>();Combined->Values=Left->Values;
     for (const auto& Field:GrantValues::Keys(*Right)) { Combined->SetField(Field,FindExactField(*Right,*Field)); }
     A[I]=MakeShared<FJsonValueObject>(Combined);
    }
   }
   else { A.Append(B); }
   R.Assembled->SetArrayField(K,A);
   if (auto* F=R.FieldOrigins.Fields.Find(At)) { F->bExactSubtree=false; }
  }
  // An explicit null on the child clears the inherited declaration.
  for (const auto& Pair:R.Original->Values) { if (Pair.Value->Type==EJson::Null) { R.Assembled->RemoveField(FString(Pair.Key.Len(),*Pair.Key)); } }
  R.Assembled->SetStringField(TEXT("name"),R.Identity.Name);R.ParentId=Base.Id;return true;
 }
 bool GenerateVersions(const FRow& Parent,TArray<FRow>& Rows,TSet<FDnd5eRecordId>& Ids,FReadState& S)
 {
  const auto V=FindExactField(*Parent.Assembled,TEXT("_versions"));if (!V) { return true; }
  const FString At=AppendPointer(Parent.Pointer,TEXT("_versions"));const TArray<FValue>* Versions=nullptr;
  if (!RequireArray(V,At,Versions,S)||Versions->Num()>1024) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid origin version list.")); }
  for (int32 I=0;I<Versions->Num();++I)
  {
   const FString P=AppendPointer(At,FString::FromInt(I));FObject Definition;
   if (!RequireObject((*Versions)[I],P,Definition,S)) { return false; }
   const auto Abstract=FindExactField(*Definition,TEXT("_abstract"));const auto Implementations=FindExactField(*Definition,TEXT("_implementations"));
   const TArray<FValue>* List=nullptr;
   if (Abstract||Implementations)
   {
    if (!Abstract||!RequireArray(Implementations,P,List,S)||List->IsEmpty()||List->Num()>1024||!CheckAllowedKeys(*Definition,{TEXT("_abstract"),TEXT("_implementations")},P,S)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid origin version template.")); }
   }
   for (int32 J=0;J<(List?List->Num():1);++J)
   {
    if (Rows.Num()>=100000) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Origin row limit exceeded.")); }
    FRow R;R.Category=Parent.Category;R.Document=Parent.Document;R.bVersion=true;R.VersionParent=Parent.Id;R.bSub=Parent.bSub;R.SubName=Parent.SubName;R.ParentId=Parent.ParentId;
    R.Pointer=List?AppendPointer(AppendPointer(P,TEXT("_implementations")),FString::FromInt(J)):P;
    FObject Decl=Definition;
    if (List)
    {
     FObject Impl,Variables;FValue Expanded=Abstract;
     if (!RequireObject((*List)[J],R.Pointer,Impl,S)||!RequireObject(FindExactField(*Impl,TEXT("_variables")),R.Pointer,Variables,S)) { return false; }
     if (!Transform(Expanded,[&](FString& T)
     {
      for (const auto& Var:Variables->Values)
      {
       if (Var.Value->Type!=EJson::String) { continue; }
       const FString Token=TEXT("{{")+FString(Var.Key.Len(),*Var.Key)+TEXT("}}");
       const FString Value=Var.Value->AsString();
       if (Value.Len()>4096||int64(T.Len())*Value.Len()>16777216) { return false; }
       T.ReplaceInline(*Token,*Value,ESearchCase::CaseSensitive);
      }
      return !T.Contains(TEXT("{{"));
     })||!RequireObject(Expanded,P,Decl,S)) { return Fail(S,Codes::InvalidFieldValue,R.Pointer,TEXT("Unresolved or excessive version variable.")); }
     for (const auto& K:GrantValues::Keys(*Impl)) { if (K!=TEXT("_variables")) { Decl->SetField(K,FindExactField(*Impl,*K)); } }
    }
    R.Original=Decl;R.Identity.Category=R.Category;R.Identity.bHasSource=true;
    if (!ReadRequiredString(*Decl,TEXT("name"),R.Pointer,R.Identity.Name,S)||!ReadRequiredString(*Decl,TEXT("source"),R.Pointer,R.Identity.SourceId,S)||
     !Dnd5e::Origins::TryMakeId(Parent.Id.DatasetNamespace,R.Identity,R.Id)||Ids.Contains(R.Id)) { return Fail(S,Codes::InvalidFieldValue,R.Pointer,TEXT("Invalid or duplicate generated identity.")); }
    Inherit(R,Parent);Overlay(R,*Decl);
    if (!ApplyMods(R,Decl,R.Pointer,S)||!SerializeValue((*Versions)[I],R.VersionDeclarationJson,P,S)) { return false; }
    auto& Origin=R.Origins.InsertDefaulted_GetRef(0);Origin.SourceId=R.Identity.SourceId;Origin.JsonPointer=R.Pointer;Origin.RelativeFilePath=R.Document->Context.RelativeFilePath;
    if (!SerializeValue(List?(*List)[J]:(*Versions)[I],Origin.AdditionalMetadataJson,R.Pointer,S)) { return false; }
    Ids.Add(R.Id);Rows.Add(MoveTemp(R));
   }
  }
  return true;
 }
 bool ReadFluff(const FJsonObject& O,const FString& At,FDnd5eSupplementaryContent& Out,FReadState& S)
 {
  if (const auto V=FindExactField(O,TEXT("entries"))) { if (!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Out.Entries,S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("images"))) { if (!ReadSupplementaryImages(V,AppendPointer(At,TEXT("images")),Out.Images,S)) { return false; } }return true;
 }
 bool Convert(FRow& Row,FDnd5eOriginRecord& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FReadState S{Row.Document->Context,Row.Document->JsonText,Issues,Row.Identity.SourceId};S.FieldOrigins=&Row.FieldOrigins;const auto& O=*Row.Assembled;const auto& At=Row.Pointer;
  Out.Identity=Row.Identity;Out.Header.RecordId=Row.Id;Out.Header.Provenance=Row.Origins;Out.bIsGeneratedVersion=Row.bVersion;Out.VersionParent=Row.VersionParent;Out.VersionDeclarationJson=Row.VersionDeclarationJson;
  if (!ReadRequiredString(O,TEXT("name"),At,Out.Header.DisplayName,S)||!ReadSourceMemberships(O,At,Out.Header.Provenance[0].Memberships,S)||!SerializeValue(MakeShared<FJsonValueObject>(Row.Assembled),Out.SourceRecordJson,At,S)) { return false; }
  if (const auto Page=FindExactField(O,TEXT("page"))) { if (!ReadPage(Page,AppendPointer(At,TEXT("page")),Out.Header.Provenance[0].Page,S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("entries")))
  {
   if (V->Type!=EJson::Array) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected origin entries array.")); }
   if (!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Out.Description,S)) { return false; }
   for (int32 I=0;I<V->AsArray().Num();++I)
   {
    const auto& Entry=V->AsArray()[I];if (Entry->Type!=EJson::Object) { continue; }
    const auto Data=FindExactField(*Entry->AsObject(),TEXT("data"));if (!Data||Data->Type!=EJson::Object) { continue; }
    bool IsFeature=false;
    if (!ReadOptionalBool(*Data->AsObject(),TEXT("isFeature"),AppendPointer(AppendPointer(At,TEXT("entries")),FString::FromInt(I)),IsFeature,S)) { return false; }
    if (IsFeature) { Out.FeatureBlockIndices.Add(I); }
   }
  }
  Out.bIsSubspecies=Row.bSub;Out.SubspeciesName=Row.SubName;Out.ParentSpecies=Row.ParentId;
  if (const auto V=FindExactField(O,TEXT("overwrite")))
  {
   TSharedPtr<FJsonObject> Overwrite;if (!RequireObject(V,At,Overwrite,S)) { return false; }
   for (const auto& K:GrantValues::Keys(*Overwrite)) { bool Flag=false;if (!ReadOptionalBool(*Overwrite,*K,At,Flag,S)) { return false; }if (Flag) { Out.OverwrittenFields.Add(K); } }
  }
  if (!ReadOriginValues(O,At,Out,S)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid origin declaration.")); }
  if (const auto Reprints=FindExactField(O,TEXT("reprintedAs")))
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(Reprints,AppendPointer(At,TEXT("reprintedAs")),A,S)) { return false; }
   for (const auto& V:*A)
   {
    FString Uid,Tag=Row.Category==Dnd5e::Category::Species?TEXT("race"):TEXT("background");
    if (V->Type==EJson::Object)
    { const auto R=V->AsObject();if (!CheckAllowedKeys(*R,{TEXT("uid"),TEXT("tag")},At,S)||!ReadRequiredString(*R,TEXT("uid"),At,Uid,S)||!ReadRequiredString(*R,TEXT("tag"),At,Tag,S)) { return false; } }
    else if (!GrantValues::Text(V,At,Uid,S)) { return false; }
    TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);FDnd5eRecordSelector Sel;FString Display;
    if (Parts.Num()!=2||!IsValidIdentityText(Parts[0])||!IsValidIdentityText(Parts[1])||!TryReadRecordSelector(Tag,Parts,Sel,Display)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid origin reprint UID or target category.")); }Out.ReprintSelectors.Add(MoveTemp(Sel));
   }
  }
  static const TSet<FString> SpeciesFields={TEXT("size"),TEXT("speed"),TEXT("soundClip"),TEXT("age"),TEXT("darkvision"),TEXT("blindsight"),TEXT("lineage"),TEXT("creatureTypes"),TEXT("heightAndWeight"),TEXT("sizeEntry"),TEXT("creatureTypeTags")};
  static const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("entries"),TEXT("prerequisite"),TEXT("ability"),TEXT("additionalSpells"),TEXT("traitTags"),TEXT("skillProficiencies"),TEXT("toolProficiencies"),TEXT("languageProficiencies"),TEXT("armorProficiencies"),TEXT("weaponProficiencies"),TEXT("skillToolLanguageProficiencies"),TEXT("resist"),TEXT("immune"),TEXT("conditionImmune"),TEXT("vulnerable"),TEXT("otherSources"),TEXT("additionalSources"),TEXT("reprintedAs"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("_versions"),TEXT("size"),TEXT("speed"),TEXT("soundClip"),TEXT("age"),TEXT("darkvision"),TEXT("blindsight"),TEXT("lineage"),TEXT("creatureTypes"),TEXT("heightAndWeight"),TEXT("sizeEntry"),TEXT("edition"),TEXT("creatureTypeTags"),TEXT("feats"),TEXT("alias"),TEXT("raceName"),TEXT("raceSource"),TEXT("overwrite"),TEXT("startingEquipment"),TEXT("fromFeature")};
  for (const TCHAR* F:{TEXT("hasFluff"),TEXT("hasFluffImages")})
  {
   if (!FindExactField(O,F)) { continue; }
   bool Flag=false;if (!ReadOptionalBool(O,F,At,Flag,S)) { return false; }
   auto& Hint=FCString::Strcmp(F,TEXT("hasFluff"))==0?Out.SupplementaryTextHint:Out.SupplementaryImagesHint;
   Hint=Flag?EDnd5eDataAvailability::Present:EDnd5eDataAvailability::Absent;
  }
  for (const auto& F:GrantValues::Keys(O))
  {
   if (Known.Contains(F)&&!(Row.Category==Dnd5e::Category::Background&&SpeciesFields.Contains(F))) { continue; }
   FDnd5eOptionExtension X;X.Field=F;X.Metadata=MakeContentMetadata(AppendPointer(At,F),S);if (!SerializeValue(FindExactField(O,*F),X.SourceJson,AppendPointer(At,F),S)) { return false; }Out.PreservedFields.Add(MoveTemp(X));AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Origins.PreservedDeclaration"),AppendPointer(At,F),TEXT("Unknown origin declaration retained explicitly."));
  }return true;
 }
 bool ReadRows(const TArray<FDnd5eJsonDocument>& Documents,TArray<FRow>& Rows,TMap<FString,int32>& Indices,TArray<FDnd5eDiagnostic>& Issues)
 {
  const FKind Kinds[]={{TEXT("race"),Dnd5e::Category::Species},{TEXT("subrace"),Dnd5e::Category::Species,false,true},{TEXT("background"),Dnd5e::Category::Background},
   {TEXT("raceFluff"),Dnd5e::Category::Species,true},{TEXT("backgroundFluff"),Dnd5e::Category::Background,true}};
  int64 Total=0;
  for (const auto& Document:Documents)
  {
   FReadState S{Document.Context,Document.JsonText,Issues,FString{}};FValue Root;FObject Object;
   Total+=Document.JsonText.Len();if (Total>67108864) { return Fail(S,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Origin document aggregate limit exceeded.")); }
   if (!ValidateReadContext(S)||!ValidateDocumentText(S)||!PreflightJson(S)||!ParseJsonDocument(Root,S)||!RequireObject(Root,TEXT(""),Object,S)||
    !CheckAllowedKeys(*Object,{TEXT("_meta"),TEXT("race"),TEXT("subrace"),TEXT("background"),TEXT("raceFluff"),TEXT("backgroundFluff")},TEXT(""),S)) { return false; }
   bool Recognized=false;
   for (const auto& Kind:Kinds)
   {
    const auto Array=FindExactField(*Object,Kind.Field);if (!Array) { continue; }Recognized=true;
    const TArray<FValue>* Values=nullptr;const FString P=AppendPointer(TEXT(""),Kind.Field);
    if (!RequireArray(Array,P,Values,S)) { return false; }
    for (int32 I=0;I<Values->Num();++I)
    {
     if (Rows.Num()>=100000) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Origin row limit exceeded.")); }
     FRow R;R.Document=&Document;R.Pointer=AppendPointer(P,FString::FromInt(I));R.Category=Kind.Category;R.bFluff=Kind.bFluff;R.bSub=Kind.bSub;
     if (!RequireObject((*Values)[I],R.Pointer,R.Original,S)||!Identity(*R.Original,R.Pointer,R,S)) { return Fail(S,Codes::InvalidFieldValue,R.Pointer,TEXT("Invalid origin identity.")); }
     const FString K=Key(R.Id,R.bFluff,R.bSub);if (Indices.Contains(K)) { return Fail(S,Codes::InvalidFieldValue,R.Pointer,TEXT("Duplicate origin identity.")); }
     Indices.Add(K,Rows.Num());Rows.Add(MoveTemp(R));
    }
   }
   if (!Recognized) { return Fail(S,Codes::MissingRequiredField,TEXT(""),TEXT("Expected an origin array.")); }
  }
  return true;
 }
}
FDnd5eJsonOriginReadResult FDnd5eJsonOriginReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;using namespace Dnd5eJsonReader::Origins;
 FDnd5eJsonOriginReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty()||Documents.Num()>1024)
 {
  auto& D=Result.Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;D.Code=TEXT("Dnd5e.Origins.InvalidInput");D.Message=TEXT("Supply 1 to 1024 documents.");return Result;
 }
 TArray<FRow> Rows;TMap<FString,int32> Indices;TSet<FDnd5eRecordId> Ids;
 if (!ReadRows(Documents,Rows,Indices,Result.Diagnostics)) { return Result; }
 const int32 PrimaryRows=Rows.Num();int32 Copies=0,Attached=0,Unmatched=0;
 for (auto& R:Rows)
 {
  if (!ResolveRaw(R,Rows,Indices,Result.Diagnostics,0)) { return Result; }
  if (!R.bFluff&&R.CopyIndex!=INDEX_NONE) { ++Copies; }
 }
 // Keep the unqualified publication name for an unnamed playable subrace.
 for (auto& R:Rows)
 {
  if (!R.bSub||!R.SubName.IsEmpty()||R.Id!=R.ParentId) { continue; }
  if (const auto* Found=Indices.Find(Key(R.ParentId)))
  {
   auto& Base=Rows[*Found];Base.Identity.Name=QualifiedName(Base.Identity.Name,TEXT("Base"));
   if (!Dnd5e::Origins::TryMakeId(Base.Document->Context.DatasetNamespace,Base.Identity,Base.Id)) { return Result; }
   Base.Assembled->SetStringField(TEXT("name"),Base.Identity.Name);
  }
 }
 for (auto& R:Rows)
 {
  if (R.bFluff) { continue; }
  FReadState S{R.Document->Context,R.Document->JsonText,Result.Diagnostics,R.Identity.SourceId};
  if (R.bSub)
  {
   const auto* Found=Indices.Find(Key(R.ParentId));
   if (!Found) { Fail(S,Codes::UnresolvedReference,R.Pointer,TEXT("Missing parent species."));return Result; }
   if (!MergeSubspecies(R,Rows[*Found],S)) { return Result; }
  }
  if (Ids.Contains(R.Id)) { Fail(S,Codes::InvalidFieldValue,R.Pointer,TEXT("Duplicate assembled identity."));return Result; }
  Ids.Add(R.Id);
 }
 TMap<FDnd5eRecordId,int32> ParentRows;
 for (int32 I=0;I<PrimaryRows;++I)
 {
  if (Rows[I].bFluff) { continue; }
  ParentRows.Add(Rows[I].Id,I);
  if (!FindExactField(*Rows[I].Assembled,TEXT("_versions"))) { continue; }
  const FRow Parent=Rows[I];FReadState S{Parent.Document->Context,Parent.Document->JsonText,Result.Diagnostics,Parent.Identity.SourceId};
  if (!GenerateVersions(Parent,Rows,Ids,S)) { return Result; }
 }
 TArray<FDnd5eOriginRecord> Candidate;
 for (auto& R:Rows)
 {
  if (R.bFluff) { continue; }
  auto& Record=Candidate.AddDefaulted_GetRef();
  if (!Convert(R,Record,Result.Diagnostics)) { return Result; }
  const int32* Found=Indices.Find(Key(R.Id,true));
  const auto* Current=R.bVersion?&Rows[ParentRows[R.VersionParent]]:&R;
  if (!Found&&R.bVersion) { Found=Indices.Find(Key(Current->Id,true)); }
  while (!Found&&Current->CopyIndex!=INDEX_NONE)
  { Current=&Rows[Current->CopyIndex];Found=Indices.Find(Key(Current->Id,true)); }
  if (!Found&&R.bSub) { Found=Indices.Find(Key(R.ParentId,true)); }
  if (Found)
  {
   auto& Lore=Rows[*Found];FReadState S{Lore.Document->Context,Lore.Document->JsonText,Result.Diagnostics,Lore.Identity.SourceId};S.FieldOrigins=&Lore.FieldOrigins;
   if (!ReadFluff(*Lore.Assembled,Lore.Pointer,Record.SupplementaryContent,S)) { return Result; }
   Lore.bUsed=true;Record.bHasSupplementaryContent=true;Record.Header.Provenance.Append(Lore.Origins);++Attached;
  }
 }
 for (const auto& R:Rows) { if (R.bFluff&&!R.bUsed) { ++Unmatched; } }
 FDnd5eOriginCatalog Catalog;TArray<FDnd5eDiagnostic> Issues;
 if (!Catalog.ReplaceRecords(Candidate,Issues)) { Result.Diagnostics.Append(Issues);return Result; }
 Result.VersionsGenerated=Rows.Num()-PrimaryRows;Result.Records=MoveTemp(Candidate);Result.CopiesResolved=Copies;
 Result.SupplementsAttached=Attached;Result.UnmatchedSupplements=Unmatched;Result.Status=EDnd5eJsonReadStatus::Success;return Result;
}
