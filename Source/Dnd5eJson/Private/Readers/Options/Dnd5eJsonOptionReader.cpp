#include "Readers/Options/Dnd5eJsonOptionReader.h"
#include "Readers/Options/Dnd5eJsonOptionValues.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Dnd5eTags.h"
namespace
{
 using namespace Dnd5eJsonReader;
 struct FRow
 {
  const FDnd5eJsonDocument* Document = nullptr;
  FString Pointer; FGameplayTag Category; bool bFluff = false;
  TSharedPtr<FJsonObject> Original, Assembled;
  FDnd5eRecordSelector Identity; FDnd5eRecordId Id;
  TArray<FDnd5eRecordProvenance> Origins;
  FReadFieldOrigins FieldOrigins;
  int32 Visit = 0;
  bool bVersion = false; FDnd5eRecordId VersionParent; FString VersionDeclarationJson;
  int32 CopyIndex = INDEX_NONE;
  bool bCopyDependency = false;
 };
 struct FKind { const TCHAR* Field; FGameplayTag Category; bool bFluff = false; };
 FString Key(const FDnd5eRecordId& Id, bool bFluff)
 { return Id.DatasetNamespace + TEXT("\n") + Id.Category.ToString() + TEXT("\n") + Id.SourceKey + (bFluff ? TEXT("\nfluff") : TEXT("\nrecord")); }
 bool ReadIdentity(const FJsonObject& O,const FString& At,FGameplayTag Category,FDnd5eRecordSelector& Out,FReadState& S)
 { Out={};Out.Category=Category;Out.bHasSource=true;return ReadRequiredString(O,TEXT("name"),At,Out.Name,S)&&ReadRequiredString(O,TEXT("source"),At,Out.SourceId,S); }
 bool ApplyArrayOperation(FJsonObject& Target,const FString& Field,const TSharedPtr<FJsonValue>& Value,const FString& At,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;FString Mode;if (!RequireObject(Value,At,O,S)||!ReadRequiredString(*O,TEXT("mode"),At,Mode,S)) { return false; }
  if ((Field!=TEXT("entries")&&Field!=TEXT("images"))||!CheckAllowedKeys(*O,{TEXT("mode"),TEXT("replace"),TEXT("items"),TEXT("names")},At,S)) { return Fail(S,Codes::UnsupportedRequiredValue,At,TEXT("Unsupported option copy array field.")); }
  const auto V=FindExactField(Target,*Field);if (!V||V->Type!=EJson::Array) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Missing option array modifier target.")); }auto A=V->AsArray();
  const auto Name=[](const TSharedPtr<FJsonValue>& X) { FString N;if (X->Type==EJson::Object) { X->AsObject()->TryGetStringField(TEXT("name"),N); }return N; };
  if (Mode==TEXT("removeArr"))
  {
   const TArray<TSharedPtr<FJsonValue>>* Names=nullptr;if (!RequireArray(FindExactField(*O,TEXT("names")),At,Names,S)) { return false; }
   for (const auto& N:*Names)
   { if (N->Type!=EJson::String||N->AsString().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected named removals.")); }const int32 Count=A.RemoveAll([&](const auto& X){return Name(X)==N->AsString();});if (Count!=1) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Named removal must identify one array member.")); } }
  }
  else if (Mode==TEXT("replaceArr")||Mode==TEXT("appendArr"))
  {
   const auto Items=FindExactField(*O,TEXT("items"));if (!Items) { return Fail(S,Codes::MissingRequiredField,At,TEXT("Array operation needs items.")); }
   const auto New=Items->Type==EJson::Array?Items->AsArray():TArray<TSharedPtr<FJsonValue>>{Items};int32 Index=A.Num();
   if (Mode==TEXT("replaceArr"))
   {
    const auto Replace=FindExactField(*O,TEXT("replace"));Index=INDEX_NONE;
    if (Replace&&Replace->Type==EJson::String)
    { for (int32 I=0;I<A.Num();++I) { if (Name(A[I])==Replace->AsString()) { if (Index!=INDEX_NONE) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Ambiguous array replacement.")); }Index=I; } } }
    else if (Replace&&Replace->Type==EJson::Object) { if (!CheckAllowedKeys(*Replace->AsObject(),{TEXT("index")},At,S)||!GrantValues::Int(FindExactField(*Replace->AsObject(),TEXT("index")),At,0,A.Num()-1,Index,S)) { return false; } }
    if (!A.IsValidIndex(Index)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Array replacement target not found.")); }A.RemoveAt(Index);
   }
   if (A.Num()+New.Num()>100000) { return Fail(S,Codes::ResourceLimitExceeded,At,TEXT("Option array limit exceeded.")); }A.Insert(New,Index);
  }
  else { return Fail(S,Codes::UnsupportedRequiredValue,At,TEXT("Unsupported option array operation.")); }
  Target.SetArrayField(Field,A);return true;
 }
 bool Resolve(FRow& Row, TArray<FRow>& Rows, const TMap<FString,int32>& Indices, TArray<FDnd5eDiagnostic>& Diagnostics, int32 Depth)
 {
  FReadState State{Row.Document->Context, Row.Document->JsonText, Diagnostics, Row.Identity.SourceId};
  if (Row.Visit == 2) { return true; }
  if (Row.Visit == 1 || Depth > 64) { return Fail(State, Codes::ResourceLimitExceeded, Row.Pointer, TEXT("Cyclic or excessive option inheritance.")); }
  Row.Visit = 1; Row.Assembled = MakeShared<FJsonObject>();
  const auto CopyValue = FindExactField(*Row.Original, TEXT("_copy"));
  if (CopyValue)
  {
   TSharedPtr<FJsonObject> Copy;
   if (!RequireObject(CopyValue, AppendPointer(Row.Pointer,TEXT("_copy")), Copy, State)) { return false; }
   if (!CheckAllowedKeys(*Copy,{TEXT("name"),TEXT("source"),TEXT("shortName"),TEXT("className"),TEXT("classSource"),TEXT("subclassShortName"),TEXT("subclassSource"),TEXT("level"),TEXT("_preserve"),TEXT("_mod")},AppendPointer(Row.Pointer,TEXT("_copy")),State)) { return false; }
   FDnd5eRecordSelector Selector; FDnd5eRecordId Target;
   if (!ReadIdentity(*Copy, AppendPointer(Row.Pointer,TEXT("_copy")), Row.Category, Selector, State) || !Dnd5e::Options::TryMakeId(Row.Id.DatasetNamespace, Selector, Target)) { return Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Invalid copy identity.")); }
   const auto* At = Indices.Find(Key(Target,Row.bFluff));
   if (!At) { return Fail(State,Codes::UnresolvedReference,AppendPointer(Row.Pointer,TEXT("_copy")),TEXT("Option copy target was not supplied.")); }
   Row.CopyIndex=*At; Rows[*At].bCopyDependency=true;
   FRow& Base = Rows[*At]; if (!Resolve(Base,Rows,Indices,Diagnostics,Depth+1)) { return false; }
   Row.Assembled->Values = Base.Assembled->Values; Row.Origins = Base.Origins; Row.FieldOrigins.Fields = Base.FieldOrigins.Fields;
   const auto PreserveValue = FindExactField(*Copy,TEXT("_preserve")); TSharedPtr<FJsonObject> Preserve;
   if (PreserveValue && !RequireObject(PreserveValue,Row.Pointer,Preserve,State)) { return false; }
   if (!Row.bVersion) for (const TCHAR* Field : {TEXT("page"),TEXT("otherSources"),TEXT("referenceSources"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("reprintedAs"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("hasToken"),TEXT("_versions")})
   {
    const auto Keep = Preserve ? FindExactField(*Preserve,Field) : nullptr;
    if (!Keep || Keep->Type != EJson::Boolean || !Keep->AsBool()) { Row.Assembled->RemoveField(Field); }
   }
   // Inherited field origins are indexed by the child's logical path.
   TMap<FString,FReadFieldOrigin> Rebased;
   for (const auto& Pair : Row.FieldOrigins.Fields)
   {
    FReadFieldOrigin Origin = Pair.Value;
    const FString Suffix = Pair.Key.Mid(Base.Pointer.Len());
    Origin.LogicalPointer = Row.Pointer + Suffix; Rebased.Add(Origin.LogicalPointer,Origin);
   }
   Row.FieldOrigins.Fields = MoveTemp(Rebased);
  }
  for (const auto& Pair : Row.Original->Values)
  {
   const FString Field(Pair.Key.Len(),*Pair.Key); if (Field.Equals(TEXT("_copy"),ESearchCase::CaseSensitive)) { continue; }
   Row.Assembled->SetField(Field,Pair.Value);
   FReadFieldOrigin Origin; Origin.LogicalPointer=AppendPointer(Row.Pointer,Field); Origin.InputPointer=Origin.LogicalPointer;
   Origin.SourceId=Row.Identity.SourceId; Origin.RelativeFilePath=Row.Document->Context.RelativeFilePath; Origin.bExactSubtree=true;
   Row.FieldOrigins.Fields.Add(Origin.LogicalPointer,Origin);
  }
  if (CopyValue)
  {
   const auto Copy=CopyValue->AsObject();
   if (const auto ModValue=FindExactField(*Copy,TEXT("_mod")))
   {
    TSharedPtr<FJsonObject> Mods; if (!RequireObject(ModValue,Row.Pointer,Mods,State)) { return false; }
    for (const auto& Pair : Mods->Values)
    {
     const FString Field(Pair.Key.Len(),*Pair.Key);
     TArray<TSharedPtr<FJsonValue>> Operations = Pair.Value->Type==EJson::Array ? Pair.Value->AsArray() : TArray<TSharedPtr<FJsonValue>>{Pair.Value};
     for (const auto& OpValue:Operations)
     {
      if (!ApplyArrayOperation(*Row.Assembled,Field,OpValue,Row.Pointer,State)) { return false; }
     FReadFieldOrigin Origin;Origin.LogicalPointer=AppendPointer(Row.Pointer,Field);Origin.InputPointer=AppendPointer(AppendPointer(Row.bVersion?Row.Pointer:AppendPointer(Row.Pointer,TEXT("_copy")),TEXT("_mod")),Field);Origin.SourceId=Row.Identity.SourceId;Origin.RelativeFilePath=Row.Document->Context.RelativeFilePath;Origin.bExactSubtree=false;Row.FieldOrigins.Fields.Add(Origin.LogicalPointer,Origin);
    }
   }
  }
  }
  FDnd5eRecordProvenance Origin; Origin.SourceId=Row.Identity.SourceId; Origin.JsonPointer=Row.Pointer; Origin.RelativeFilePath=Row.Document->Context.RelativeFilePath;
  if (!SerializeValue(MakeShared<FJsonValueObject>(Row.Original),Origin.AdditionalMetadataJson,Row.Pointer,State)) { return false; }
  Row.Origins.Insert(MoveTemp(Origin),0); Row.FieldOrigins.RowPrefix=Row.Pointer+TEXT("/"); Row.Visit=2; return true;
 }
 bool ReadFluff(const FJsonObject& O,const FString& At,FDnd5eSupplementaryContent& Out,FReadState& S)
 {
  if (const auto V=FindExactField(O,TEXT("entries"))) { if (!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Out.Entries,S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("images"))) { if (!ReadSupplementaryImages(V,AppendPointer(At,TEXT("images")),Out.Images,S)) { return false; } }return true;
 }
 bool Convert(FRow& Row,FDnd5eCharacterOption& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FReadState S{Row.Document->Context,Row.Document->JsonText,Issues,Row.Identity.SourceId};S.FieldOrigins=&Row.FieldOrigins;const auto& O=*Row.Assembled;const auto& At=Row.Pointer;
  Out.Identity=Row.Identity;Out.Header.RecordId=Row.Id;Out.Header.Provenance=Row.Origins;Out.bIsGeneratedVersion=Row.bVersion;Out.VersionParent=Row.VersionParent;Out.VersionDeclarationJson=Row.VersionDeclarationJson;
  if (!ReadRequiredString(O,TEXT("name"),At,Out.Header.DisplayName,S)||!ReadSourceMemberships(O,At,Out.Header.Provenance[0].Memberships,S)||!SerializeValue(MakeShared<FJsonValueObject>(Row.Assembled),Out.SourceRecordJson,At,S)) { return false; }
  if (const auto Page=FindExactField(O,TEXT("page"))) { if (!ReadPage(Page,AppendPointer(At,TEXT("page")),Out.Header.Provenance[0].Page,S)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("entries"))) { if (!ReadBlocks(V,AppendPointer(At,TEXT("entries")),Out.Description,S)) { return false; } }
  if (!ReadOptionValues(O,At,Out,S)) { return false; }
  if (const auto Reprints=FindExactField(O,TEXT("reprintedAs")))
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(Reprints,AppendPointer(At,TEXT("reprintedAs")),A,S)) { return false; }
   for (const auto& V:*A)
   {
    FString Uid,Tag=Row.Category==Dnd5e::Category::Feat?TEXT("feat"):TEXT("optfeature");
    if (V->Type==EJson::Object)
    { const auto R=V->AsObject();if (!CheckAllowedKeys(*R,{TEXT("uid"),TEXT("tag")},At,S)||!ReadRequiredString(*R,TEXT("uid"),At,Uid,S)||!ReadRequiredString(*R,TEXT("tag"),At,Tag,S)) { return false; } }
    else if (!GrantValues::Text(V,At,Uid,S)) { return false; }
    TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);FDnd5eRecordSelector Sel;FString Display;
    if (Parts.Num()!=2||!IsValidIdentityText(Parts[0])||!IsValidIdentityText(Parts[1])||!TryReadRecordSelector(Tag,Parts,Sel,Display)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Invalid option reprint UID or target category.")); }Out.ReprintSelectors.Add(MoveTemp(Sel));
   }
  }
  const TSet<FString> Known={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("entries"),TEXT("featureType"),TEXT("category"),TEXT("prerequisite"),TEXT("ability"),TEXT("additionalSpells"),TEXT("optionalfeatureProgression"),TEXT("featProgression"),TEXT("consumes"),TEXT("repeatable"),TEXT("repeatableHidden"),TEXT("isClassFeatureVariant"),TEXT("traitTags"),TEXT("senses"),TEXT("bonusSenses"),TEXT("skillProficiencies"),TEXT("toolProficiencies"),TEXT("languageProficiencies"),TEXT("armorProficiencies"),TEXT("weaponProficiencies"),TEXT("savingThrowProficiencies"),TEXT("skillToolLanguageProficiencies"),TEXT("expertise"),TEXT("resist"),TEXT("immune"),TEXT("conditionImmune"),TEXT("otherSources"),TEXT("additionalSources"),TEXT("reprintedAs"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("_versions")};
  for (const TCHAR* F:{TEXT("hasFluff"),TEXT("hasFluffImages")}) { bool Flag=false;if (!ReadOptionalBool(O,F,At,Flag,S)) { return false; } }
  for (const auto& F:GrantValues::Keys(O))
  {
   if (Known.Contains(F)) { continue; }FDnd5eOptionExtension X;X.Field=F;X.Metadata=MakeContentMetadata(AppendPointer(At,F),S);if (!SerializeValue(FindExactField(O,*F),X.SourceJson,AppendPointer(At,F),S)) { return false; }Out.PreservedFields.Add(MoveTemp(X));AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Options.PreservedDeclaration"),AppendPointer(At,F),TEXT("Unknown option declaration retained explicitly."));
  }return true;
 }
}
FDnd5eJsonOptionReadResult FDnd5eJsonOptionReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader; FDnd5eJsonOptionReadResult Result; Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty() || Documents.Num()>1024) { FDnd5eDiagnostic D; D.Severity=EDnd5eDiagnosticSeverity::Error; D.Code=TEXT("Dnd5e.Options.InvalidInput"); D.Message=TEXT("Supply 1 to 1024 documents."); Result.Diagnostics.Add(D); return Result; }
 const FKind Kinds[]={{TEXT("feat"),Dnd5e::Category::Feat},{TEXT("optionalfeature"),Dnd5e::Category::OptionalFeature},{TEXT("featFluff"),Dnd5e::Category::Feat,true},{TEXT("optionalfeatureFluff"),Dnd5e::Category::OptionalFeature,true}};
 TArray<FRow> Rows; TMap<FString,int32> Indices; int64 Total=0;
 for (const auto& Document:Documents)
 {
  FReadState State{Document.Context,Document.JsonText,Result.Diagnostics,FString{}}; TSharedPtr<FJsonValue> Root; TSharedPtr<FJsonObject> Object;
  Total+=Document.JsonText.Len(); if (Total>67108864) { Fail(State,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Option document aggregate limit exceeded.")); return Result; }
  if (!ValidateReadContext(State)||!ValidateDocumentText(State)||!PreflightJson(State)||!ParseJsonDocument(Root,State)||!RequireObject(Root,TEXT(""),Object,State)) { return Result; }
  for (const auto& Field:Object->Values)
  {
   const FString Name(Field.Key.Len(),*Field.Key); bool Known=Name.Equals(TEXT("_meta"),ESearchCase::CaseSensitive);
   for (const auto& Kind:Kinds) { Known|=Name.Equals(Kind.Field,ESearchCase::CaseSensitive); }
   if (!Known) { Fail(State,Codes::UnsupportedRequiredValue,AppendPointer(TEXT(""),Name),TEXT("Unsupported option document array.")); return Result; }
  }
  bool Recognized=false;
  for (const auto& Kind:Kinds)
  {
   const auto Array=FindExactField(*Object,Kind.Field); if (!Array) { continue; } Recognized=true;
   const TArray<TSharedPtr<FJsonValue>>* Values=nullptr; if (!RequireArray(Array,AppendPointer(TEXT(""),Kind.Field),Values,State)) { return Result; }
   for (int32 Index=0;Index<Values->Num();++Index)
   {
    if (Rows.Num()>=100000) { Fail(State,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Class row limit exceeded.")); return Result; }
    FRow Row; Row.Document=&Document; Row.Pointer=AppendPointer(AppendPointer(TEXT(""),Kind.Field),FString::FromInt(Index)); Row.Category=Kind.Category; Row.bFluff=Kind.bFluff;
    if (!RequireObject((*Values)[Index],Row.Pointer,Row.Original,State)||!ReadIdentity(*Row.Original,Row.Pointer,Kind.Category,Row.Identity,State)||!Dnd5e::Options::TryMakeId(Document.Context.DatasetNamespace,Row.Identity,Row.Id))
    { Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Invalid qualified option row identity.")); return Result; }
    const FString K=Key(Row.Id,Row.bFluff); if (Indices.Contains(K)) { Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Duplicate option row identity.")); return Result; }
    Indices.Add(K,Rows.Num()); Rows.Add(MoveTemp(Row));
   }
  }
  if (!Recognized) { Fail(State,Codes::MissingRequiredField,TEXT(""),TEXT("No option arrays were selected.")); return Result; }
 }
 const int32 PrimaryRows=Rows.Num();int32 Versions=0;
 for (int32 ParentIndex=0;ParentIndex<PrimaryRows;++ParentIndex)
 {
  if (Rows[ParentIndex].bFluff) { continue; }const auto VersionsValue=FindExactField(*Rows[ParentIndex].Original,TEXT("_versions"));if (!VersionsValue) { continue; }
  const auto Parent=Rows[ParentIndex];FReadState S{Parent.Document->Context,Parent.Document->JsonText,Result.Diagnostics,Parent.Identity.SourceId};const TArray<TSharedPtr<FJsonValue>>* A=nullptr;
  if (!RequireArray(VersionsValue,AppendPointer(Parent.Pointer,TEXT("_versions")),A,S)||A->Num()>1024) { return Result; }
  for (int32 I=0;I<A->Num();++I)
  {
   if (Rows.Num()>=100000) { Fail(S,Codes::ResourceLimitExceeded,Parent.Pointer,TEXT("Option version limit exceeded."));return Result; }
   FRow V;V.Document=Parent.Document;V.Pointer=AppendPointer(AppendPointer(Parent.Pointer,TEXT("_versions")),FString::FromInt(I));V.Category=Parent.Category;V.bVersion=true;V.VersionParent=Parent.Id;TSharedPtr<FJsonObject> Declaration;
   if (!RequireObject((*A)[I],V.Pointer,Declaration,S)||!ReadIdentity(*Declaration,V.Pointer,V.Category,V.Identity,S)||!Dnd5e::Options::TryMakeId(Parent.Id.DatasetNamespace,V.Identity,V.Id)||!SerializeValue((*A)[I],V.VersionDeclarationJson,V.Pointer,S)) { return Result; }
   V.Original=MakeShared<FJsonObject>();V.Original->Values=Declaration->Values;V.Original->RemoveField(TEXT("_mod"));
   auto Copy=MakeShared<FJsonObject>();Copy->SetStringField(TEXT("name"),Parent.Identity.Name);Copy->SetStringField(TEXT("source"),Parent.Identity.SourceId);
   if (const auto Mod=FindExactField(*Declaration,TEXT("_mod"))) { Copy->SetField(TEXT("_mod"),Mod); }V.Original->SetObjectField(TEXT("_copy"),Copy);
   const FString K=Key(V.Id,false);if (Indices.Contains(K)) { Fail(S,Codes::InvalidFieldValue,V.Pointer,TEXT("Duplicate option version identity."));return Result; }Indices.Add(K,Rows.Num());Rows.Add(MoveTemp(V));++Versions;
  }
 }
 for (auto& Row:Rows) { if (!Resolve(Row,Rows,Indices,Result.Diagnostics,0)) { return Result; } }
 TArray<FDnd5eCharacterOption> Candidate; int32 Copies=0,Attached=0,Unmatched=0;
 for (auto& Row:Rows)
 {
  if (Row.bFluff) { continue; } FDnd5eCharacterOption Record;
  if (!Convert(Row,Record,Result.Diagnostics)) { return Result; }
  if (!Row.bVersion&&FindExactField(*Row.Original,TEXT("_copy"))) { ++Copies; }
  int32 SupplementIndex=INDEX_NONE;
  if (const auto* Found=Indices.Find(Key(Row.Id,true))) { SupplementIndex=*Found; }
  if (SupplementIndex==INDEX_NONE)
  {
   int32 Base=Row.CopyIndex;while (Base!=INDEX_NONE) { if (const auto* Found=Indices.Find(Key(Rows[Base].Id,true))) { SupplementIndex=*Found;break; }Base=Rows[Base].CopyIndex; }
  }
  if (SupplementIndex!=INDEX_NONE)
  {
   auto& Supplement=Rows[SupplementIndex]; FReadState State{Supplement.Document->Context,Supplement.Document->JsonText,Result.Diagnostics,Supplement.Identity.SourceId}; State.FieldOrigins=&Supplement.FieldOrigins;
   if (!ReadFluff(*Supplement.Assembled,Supplement.Pointer,Record.SupplementaryContent,State)) { return Result; }
   Record.bHasSupplementaryContent=true; Record.Header.Provenance.Append(Supplement.Origins); ++Attached;
  }
  Candidate.Add(MoveTemp(Record));
 }
 for (const auto& Row:Rows) { if (Row.bFluff&&!Row.bCopyDependency&&!Indices.Contains(Key(Row.Id,false))) { ++Unmatched; } }
 FDnd5eOptionCatalog Validation; TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Candidate,Issues)) { Result.Diagnostics.Append(Issues); return Result; }
 Result.VersionsGenerated=Versions;Result.Records=MoveTemp(Candidate); Result.CopiesResolved=Copies; Result.SupplementsAttached=Attached; Result.UnmatchedSupplements=Unmatched; Result.Status=EDnd5eJsonReadStatus::Success; return Result;
}
