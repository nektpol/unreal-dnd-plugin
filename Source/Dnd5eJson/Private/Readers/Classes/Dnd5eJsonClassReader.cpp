#include "Readers/Classes/Dnd5eJsonClassReader.h"
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Catalog/Classes/Dnd5eClassCatalog.h"
#include "Dnd5eTags.h"
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"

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
  int32 CopyIndex = INDEX_NONE;
  bool bCopyDependency = false;
 };
 struct FKind { const TCHAR* Field; FGameplayTag Category; bool bFluff = false; };
 FString Key(const FDnd5eRecordId& Id, bool bFluff)
 { return Id.DatasetNamespace + TEXT("\n") + Id.Category.ToString() + TEXT("\n") + Id.SourceKey + (bFluff ? TEXT("\nfluff") : TEXT("\nrecord")); }
 FGameplayTag Ability(const FString& Value)
 {
  const struct { const TCHAR* Key; FGameplayTag Tag; } Values[] = {{TEXT("str"),Dnd5e::Ability::Strength},{TEXT("dex"),Dnd5e::Ability::Dexterity},{TEXT("con"),Dnd5e::Ability::Constitution},
   {TEXT("int"),Dnd5e::Ability::Intelligence},{TEXT("wis"),Dnd5e::Ability::Wisdom},{TEXT("cha"),Dnd5e::Ability::Charisma}};
  for (const auto& V : Values) { if (Value.Equals(V.Key, ESearchCase::CaseSensitive)) { return V.Tag; } } return {};
 }
 bool ReadIdentity(const FJsonObject& Object, const FString& Pointer, FGameplayTag Category, FDnd5eRecordSelector& Out, FReadState& State)
 {
  Out = {}; Out.Category = Category; Out.bHasSource = true;
  const TCHAR* NameField = Category == Dnd5e::Category::Subclass ? TEXT("shortName") : TEXT("name");
  if (!ReadRequiredString(Object, NameField, Pointer, Out.Name, State) || !ReadRequiredString(Object, TEXT("source"), Pointer, Out.SourceId, State)) { return false; }
  if (Category == Dnd5e::Category::Class) { return true; }
  FDnd5eSubclassSelector Parent; Parent.bHasClassSource = true;
  if (!ReadRequiredString(Object, TEXT("className"), Pointer, Parent.ClassName, State) || !ReadRequiredString(Object, TEXT("classSource"), Pointer, Parent.ClassSourceId, State)) { return false; }
  if (Category == Dnd5e::Category::Subclass) { Out.Qualifier = FInstancedStruct::Make<FDnd5eSubclassSelector>(Parent); return true; }
  FDnd5eClassFeatureSelector Feature; Feature.ClassName = Parent.ClassName; Feature.bHasClassSource = true; Feature.ClassSourceId = Parent.ClassSourceId; FString Literal;
  if (!ReadRequiredInteger(Object, TEXT("level"), Pointer, 1, 20, Feature.Level, Literal, State)) { return false; }
  if (Category == Dnd5e::Category::ClassFeature) { Out.Qualifier = FInstancedStruct::Make<FDnd5eClassFeatureSelector>(Feature); return true; }
  FDnd5eSubclassFeatureSelector Subclass; Subclass.ClassFeature = Feature; Subclass.bHasSubclassSource = true;
  if (!ReadRequiredString(Object, TEXT("subclassShortName"), Pointer, Subclass.SubclassShortName, State) || !ReadRequiredString(Object, TEXT("subclassSource"), Pointer, Subclass.SubclassSourceId, State)) { return false; }
  Out.Qualifier = FInstancedStruct::Make<FDnd5eSubclassFeatureSelector>(Subclass); return true;
 }
 bool Resolve(FRow& Row, TArray<FRow>& Rows, const TMap<FString,int32>& Indices, TArray<FDnd5eDiagnostic>& Diagnostics, int32 Depth)
 {
  FReadState State{Row.Document->Context, Row.Document->JsonText, Diagnostics, Row.Identity.SourceId};
  if (Row.Visit == 2) { return true; }
  if (Row.Visit == 1 || Depth > 64) { return Fail(State, Codes::ResourceLimitExceeded, Row.Pointer, TEXT("Cyclic or excessive class inheritance.")); }
  Row.Visit = 1; Row.Assembled = MakeShared<FJsonObject>();
  const auto CopyValue = FindExactField(*Row.Original, TEXT("_copy"));
  if (CopyValue)
  {
   TSharedPtr<FJsonObject> Copy;
   if (!RequireObject(CopyValue, AppendPointer(Row.Pointer,TEXT("_copy")), Copy, State)) { return false; }
   if (!CheckAllowedKeys(*Copy,{TEXT("name"),TEXT("source"),TEXT("shortName"),TEXT("className"),TEXT("classSource"),TEXT("subclassShortName"),TEXT("subclassSource"),TEXT("level"),TEXT("_preserve"),TEXT("_mod")},AppendPointer(Row.Pointer,TEXT("_copy")),State)) { return false; }
   FDnd5eRecordSelector Selector; FDnd5eRecordId Target;
   if (!ReadIdentity(*Copy, AppendPointer(Row.Pointer,TEXT("_copy")), Row.Category, Selector, State) || !Dnd5e::Classes::TryMakeId(Row.Id.DatasetNamespace, Selector, Target)) { return Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Invalid copy identity.")); }
   const auto* At = Indices.Find(Key(Target,Row.bFluff));
   if (!At) { return Fail(State,Codes::UnresolvedReference,AppendPointer(Row.Pointer,TEXT("_copy")),TEXT("Class copy target was not supplied.")); }
   Row.CopyIndex=*At; Rows[*At].bCopyDependency=true;
   FRow& Base = Rows[*At]; if (!Resolve(Base,Rows,Indices,Diagnostics,Depth+1)) { return false; }
   Row.Assembled->Values = Base.Assembled->Values; Row.Origins = Base.Origins; Row.FieldOrigins.Fields = Base.FieldOrigins.Fields;
   const auto PreserveValue = FindExactField(*Copy,TEXT("_preserve")); TSharedPtr<FJsonObject> Preserve;
   if (PreserveValue && !RequireObject(PreserveValue,Row.Pointer,Preserve,State)) { return false; }
   for (const TCHAR* Field : {TEXT("page"),TEXT("otherSources"),TEXT("referenceSources"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("reprintedAs"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("hasToken"),TEXT("_versions")})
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
      TSharedPtr<FJsonObject> Op; FString Mode;
      if (!RequireObject(OpValue,Row.Pointer,Op,State) || !ReadRequiredString(*Op,TEXT("mode"),Row.Pointer,Mode,State)) { return false; }
      if (!Row.bFluff || !Mode.Equals(TEXT("appendArr"),ESearchCase::CaseSensitive) || !Field.Equals(TEXT("images"),ESearchCase::CaseSensitive))
      { return Fail(State,Codes::UnsupportedRequiredValue,Row.Pointer,TEXT("Unsupported class copy modifier.")); }
      const auto Items=FindExactField(*Op,TEXT("items")); if (!Items) { return Fail(State,Codes::MissingRequiredField,Row.Pointer,TEXT("Append needs items.")); }
      TArray<TSharedPtr<FJsonValue>> Result;
      if (const auto Existing=FindExactField(*Row.Assembled,*Field)) { if (Existing->Type!=EJson::Array) { return Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Append target must be an array.")); } Result=Existing->AsArray(); }
      if (Items->Type==EJson::Array) { Result.Append(Items->AsArray()); } else { Result.Add(Items); }
      Row.Assembled->SetArrayField(Field,Result);
     }
    }
   }
  }
  FDnd5eRecordProvenance Origin; Origin.SourceId=Row.Identity.SourceId; Origin.JsonPointer=Row.Pointer; Origin.RelativeFilePath=Row.Document->Context.RelativeFilePath;
  if (!SerializeValue(MakeShared<FJsonValueObject>(Row.Original),Origin.AdditionalMetadataJson,Row.Pointer,State)) { return false; }
  Row.Origins.Insert(MoveTemp(Origin),0); Row.FieldOrigins.RowPrefix=Row.Pointer+TEXT("/"); Row.Visit=2; return true;
 }
 bool OptionalString(const FJsonObject& O,const TCHAR* Key,const FString& At,FString& Out,FReadState& S)
 { return !FindExactField(O,Key) || ReadRequiredString(O,Key,At,Out,S); }
 bool ReadFluff(const FJsonObject& O,const FString& At,FDnd5eSupplementaryContent& Out,FReadState& State)
 {
  if (const auto Entries=FindExactField(O,TEXT("entries"))) { if (!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),Out.Entries,State)) { return false; } }
  if (const auto Images=FindExactField(O,TEXT("images"))) { if (!ReadSupplementaryImages(Images,AppendPointer(At,TEXT("images")),Out.Images,State)) { return false; } }
  return true;
 }
 bool Convert(FRow& Row,FDnd5eClassRecord& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
  FReadState State{Row.Document->Context,Row.Document->JsonText,Diagnostics,Row.Identity.SourceId}; State.FieldOrigins=&Row.FieldOrigins;
  const auto& O=*Row.Assembled; const FString& At=Row.Pointer;
  Out.Identity=Row.Identity; Out.Header.RecordId=Row.Id; Out.Header.Provenance=Row.Origins;
  if (!ReadRequiredString(O,TEXT("name"),At,Out.Header.DisplayName,State) || !ReadSourceMemberships(O,At,Out.Header.Provenance[0].Memberships,State)) { return false; }
  if (const auto Page=FindExactField(O,TEXT("page"))) { if (!ReadPage(Page,AppendPointer(At,TEXT("page")),Out.Header.Provenance[0].Page,State)) { return false; } }
  if (!SerializeValue(MakeShared<FJsonValueObject>(Row.Assembled),Out.SourceRecordJson,At,State)) { return false; }
  if (const auto Entries=FindExactField(O,TEXT("entries"))) { if (!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),Out.Description,State)) { return false; } }
  if (!OptionalString(O,TEXT("shortName"),At,Out.ShortName,State)) { return false; }
  FDnd5eClassFeatureSelector Feature;
  if (const auto* Q=Out.Identity.Qualifier.GetPtr<FDnd5eClassFeatureSelector>()) { Feature=*Q; Out.Level=Feature.Level; }
  if (const auto* Q=Out.Identity.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>())
  {
   Feature=Q->ClassFeature; Out.Level=Feature.Level;
   Out.ParentSubclass.Category=Dnd5e::Category::Subclass; Out.ParentSubclass.Name=Q->SubclassShortName; Out.ParentSubclass.bHasSource=Q->bHasSubclassSource; Out.ParentSubclass.SourceId=Q->SubclassSourceId;
   FDnd5eSubclassSelector Parent; Parent.ClassName=Feature.ClassName; Parent.bHasClassSource=Feature.bHasClassSource; Parent.ClassSourceId=Feature.ClassSourceId;
   Out.ParentSubclass.Qualifier=FInstancedStruct::Make<FDnd5eSubclassSelector>(Parent);
  }
  if (const auto* Q=Out.Identity.Qualifier.GetPtr<FDnd5eSubclassSelector>()) { Feature.ClassName=Q->ClassName; Feature.bHasClassSource=Q->bHasClassSource; Feature.ClassSourceId=Q->ClassSourceId; }
  if (!Feature.ClassName.IsEmpty()) { Out.ParentClass.Category=Dnd5e::Category::Class; Out.ParentClass.Name=Feature.ClassName; Out.ParentClass.bHasSource=Feature.bHasClassSource; Out.ParentClass.SourceId=Feature.ClassSourceId; }
  FString Edition; if (!OptionalString(O,TEXT("edition"),At,Edition,State)) { return false; }
  if (Edition.Equals(TEXT("classic"),ESearchCase::CaseSensitive)) { Out.Header.Classification.AddTag(Dnd5e::Rules::Edition::Original2014); }
  else if (Edition.Equals(TEXT("one"),ESearchCase::CaseSensitive)) { Out.Header.Classification.AddTag(Dnd5e::Rules::Edition::Revised2024); }
  else if (!Edition.IsEmpty()) { AddDiagnostic(State,EDnd5eDiagnosticSeverity::Warning,Codes::PreservedUnsupportedMetadata,AppendPointer(At,TEXT("edition")),TEXT("Unrecognized explicit edition retained in source.")); }
  if (const auto Hd=FindExactField(O,TEXT("hd")))
  {
   TSharedPtr<FJsonObject> Dice; int32 Number=0,Faces=0; FString Literal;
   if (!RequireObject(Hd,AppendPointer(At,TEXT("hd")),Dice,State) || !ReadRequiredInteger(*Dice,TEXT("number"),At,1,100,Number,Literal,State) || !ReadRequiredInteger(*Dice,TEXT("faces"),At,2,1000,Faces,Literal,State)) { return false; }
   Out.bHasHitDice=true; Out.HitDice.Expression=FString::Printf(TEXT("%dd%d"),Number,Faces); Out.HitDice.Syntax=TEXT("5etools");
  }
  if (const auto Saves=FindExactField(O,TEXT("proficiency")))
  {
   const TArray<TSharedPtr<FJsonValue>>* Values=nullptr; if (!RequireArray(Saves,AppendPointer(At,TEXT("proficiency")),Values,State)) { return false; }
   for (const auto& V:*Values) { if (V->Type!=EJson::String || !Ability(V->AsString()).IsValid()) { return Fail(State,Codes::UnsupportedRequiredValue,At,TEXT("Invalid saving throw ability.")); } Out.SavingThrows.AddTag(Ability(V->AsString())); }
  }
  FString CastingAbility;
  if (!OptionalString(O,TEXT("spellcastingAbility"),At,CastingAbility,State)) { return false; }
  if (!CastingAbility.IsEmpty()) { Out.SpellcastingAbility=Ability(CastingAbility); if (!Out.SpellcastingAbility.IsValid()) { return Fail(State,Codes::UnsupportedRequiredValue,At,TEXT("Unsupported spellcasting ability.")); } }
  if (!OptionalString(O,TEXT("casterProgression"),At,Out.CasterProgression,State) || !OptionalString(O,TEXT("preparedSpells"),At,Out.PreparedSpellsExpression,State) ||
   !OptionalString(O,TEXT("preparedSpellsChange"),At,Out.PreparedSpellsChange,State) || !OptionalString(O,TEXT("subclassTitle"),At,Out.SubclassTitle,State) || !OptionalString(O,TEXT("type"),At,Out.FeatureType,State) ||
   !ReadOptionalBool(O,TEXT("isSidekick"),At,Out.bIsSidekick,State) || !ReadOptionalBool(O,TEXT("isClassFeatureVariant"),At,Out.bIsVariantFeature,State)) { return false; }
  if (FindExactField(O,TEXT("header"))) { FString Literal; Out.bHasHeaderLevel=true; if (!ReadRequiredInteger(O,TEXT("header"),At,0,20,Out.HeaderLevel,Literal,State)) { return false; } }
  if (const auto Consumes=FindExactField(O,TEXT("consumes")))
  {
   TSharedPtr<FJsonObject> Resource; const FString Pointer=AppendPointer(At,TEXT("consumes")); FString Literal;
   if (!RequireObject(Consumes,Pointer,Resource,State) || !ReadRequiredString(*Resource,TEXT("name"),Pointer,Out.ConsumedResource,State)) { return false; }
   if (FindExactField(*Resource,TEXT("amount"))) { Out.bHasResourceAmount=true; if (!ReadRequiredInteger(*Resource,TEXT("amount"),Pointer,0,MAX_int32,Out.ResourceAmount,Literal,State)) { return false; } }
   if (FindExactField(*Resource,TEXT("amountMin")) || FindExactField(*Resource,TEXT("amountMax")))
   {
    Out.bHasResourceRange=true;
    if (!ReadRequiredInteger(*Resource,TEXT("amountMin"),Pointer,0,MAX_int32,Out.ResourceMinimum,Literal,State) || !ReadRequiredInteger(*Resource,TEXT("amountMax"),Pointer,Out.ResourceMinimum,MAX_int32,Out.ResourceMaximum,Literal,State)) { return false; }
   }
  }
  for (const TCHAR* Field:{TEXT("cantripProgression"),TEXT("spellsKnownProgression"),TEXT("preparedSpellsProgression"),TEXT("spellsKnownProgressionFixed")})
  {
   const auto Value=FindExactField(O,Field); if (!Value) { continue; }
   const TArray<TSharedPtr<FJsonValue>>* Values=nullptr; if (!RequireArray(Value,AppendPointer(At,Field),Values,State)) { return false; }
   if (Values->Num()>20) { return Fail(State,Codes::ResourceLimitExceeded,At,TEXT("Progression exceeds 20 class levels.")); }
   FDnd5eClassProgression P; P.Field=Field; P.Metadata=MakeContentMetadata(AppendPointer(At,Field),State);
   for (int32 Index=0;Index<Values->Num();++Index) { FDnd5eNumber Number; if (!ReadNonnegativeNumber((*Values)[Index],AppendPointer(AppendPointer(At,Field),FString::FromInt(Index)),Number,State)) { return false; } P.Values.Add(MoveTemp(Number)); }
   Out.Progressions.Add(MoveTemp(P));
  }
  for (const TCHAR* Field:{TEXT("classFeatures"),TEXT("subclassFeatures")})
  {
   const auto Value=FindExactField(O,Field); if (!Value) { continue; }
   const bool Subclass=FCString::Strcmp(Field,TEXT("subclassFeatures"))==0;
   const TArray<TSharedPtr<FJsonValue>>* Values=nullptr; if (!RequireArray(Value,AppendPointer(At,Field),Values,State)) { return false; }
   for (int32 Index=0;Index<Values->Num();++Index)
   {
    const auto& V=(*Values)[Index]; const FString Pointer=AppendPointer(AppendPointer(At,Field),FString::FromInt(Index));
    FDnd5eClassFeatureLink Link;
    if (V->Type==EJson::String) { Link.SourceUid=V->AsString(); }
    else
    {
     TSharedPtr<FJsonObject> Obj; FString Display;
     if (!RequireObject(V,Pointer,Obj,State) || !ReadRequiredString(*Obj,Subclass?TEXT("subclassFeature"):TEXT("classFeature"),Pointer,Link.SourceUid,State) ||
      !ReadOptionalBool(*Obj,TEXT("gainSubclassFeature"),Pointer,Link.bGainSubclassFeature,State) || !ReadOptionalBool(*Obj,TEXT("gainSubclassFeatureHasContent"),Pointer,Link.bGainSubclassFeatureHasContent,State) ||
      !OptionalString(*Obj,TEXT("tableDisplayName"),Pointer,Display,State) || !ReadInlines(Display,AppendPointer(Pointer,TEXT("tableDisplayName")),Link.TableDisplayName,State)) { return false; }
    }
    if (!Dnd5e::Classes::ParseFeatureUid(Link.SourceUid,Subclass?Dnd5e::Category::SubclassFeature:Dnd5e::Category::ClassFeature,false,Link.DeclaredSelector) ||
     !Dnd5e::Classes::CompleteSelector(Link.DeclaredSelector,Link.EffectiveSelector) || !Dnd5e::Classes::TryMakeId(Row.Id.DatasetNamespace,Link.EffectiveSelector,Link.TargetId))
    { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Malformed feature UID.")); }
    FDnd5eRecordId DeclaredId; Link.bAppliedSourceDefaults=!Dnd5e::Classes::TryMakeId(Row.Id.DatasetNamespace,Link.DeclaredSelector,DeclaredId);
    Link.Metadata=MakeContentMetadata(Pointer,State); Out.Features.Add(MoveTemp(Link));
   }
  }
  for (const TCHAR* Field:{TEXT("classTableGroups"),TEXT("subclassTableGroups")})
  {
   const auto Value=FindExactField(O,Field); if (!Value) { continue; }
   const TArray<TSharedPtr<FJsonValue>>* Values=nullptr; if (!RequireArray(Value,AppendPointer(At,Field),Values,State)) { return false; }
   for (int32 Index=0;Index<Values->Num();++Index)
   {
    const FString Pointer=AppendPointer(AppendPointer(At,Field),FString::FromInt(Index)); TSharedPtr<FJsonObject> Group;
    if (!RequireObject((*Values)[Index],Pointer,Group,State)) { return false; }
    auto Table=MakeShared<FJsonObject>(); Table->Values=Group->Values; Table->SetStringField(TEXT("type"),TEXT("table"));
    Table->RemoveField(TEXT("subclasses")); const auto Title=FindExactField(*Group,TEXT("title")); Table->RemoveField(TEXT("title")); if (Title) { Table->SetField(TEXT("caption"),Title); }
    FReadFieldOrigins Mapping=Row.FieldOrigins; FReadState TableState=State; TableState.FieldOrigins=&Mapping;
    if (const auto SpellRows=FindExactField(*Group,TEXT("rowsSpellProgression")))
    {
     Table->RemoveField(TEXT("rowsSpellProgression")); Table->SetField(TEXT("rows"),SpellRows);
     FReadFieldOrigin Origin; Origin.LogicalPointer=AppendPointer(Pointer,TEXT("rows")); Origin.InputPointer=AppendPointer(Pointer,TEXT("rowsSpellProgression")); Origin.SourceId=Row.Identity.SourceId; Origin.bExactSubtree=true;
     Origin.RelativeFilePath=Row.Document->Context.RelativeFilePath; Mapping.Fields.Add(Origin.LogicalPointer,Origin);
    }
    FDnd5eContentBlock Block; if (!ReadContent(MakeShared<FJsonValueObject>(Table),Pointer,Block,TableState)) { return false; }
    if (!SerializeValue((*Values)[Index],Block.Metadata.AdditionalMetadataJson,Pointer,State)) { return false; } Out.LevelTables.Add(MoveTemp(Block));
   }
  }
  if (const auto Reprints=FindExactField(O,TEXT("reprintedAs")))
  {
   const TArray<TSharedPtr<FJsonValue>>* Values=nullptr; if (!RequireArray(Reprints,AppendPointer(At,TEXT("reprintedAs")),Values,State)) { return false; }
   for (int32 Index=0;Index<Values->Num();++Index)
   {
    const auto& V=(*Values)[Index]; const FString Pointer=AppendPointer(AppendPointer(At,TEXT("reprintedAs")),FString::FromInt(Index));
    if (V->Type!=EJson::String) { return Fail(State,Codes::UnsupportedRequiredValue,Pointer,TEXT("Unsupported class reprint declaration.")); }
    TArray<FString> Parts; V->AsString().ParseIntoArray(Parts,TEXT("|"),false); FDnd5eRecordSelector Selector;
    Selector.Category=Row.Category;
    if (Row.Category==Dnd5e::Category::Class)
    {
     if (Parts.Num()!=2) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Class reprint needs name|source.")); }
     Selector.Name=Parts[0]; Selector.bHasSource=!Parts[1].IsEmpty(); Selector.SourceId=Parts[1];
    }
    else if (Row.Category==Dnd5e::Category::Subclass)
    {
     if (Parts.Num()!=4) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Subclass reprint needs name|class|classSource|source.")); }
     Selector.Name=Parts[0]; Selector.bHasSource=!Parts[3].IsEmpty(); Selector.SourceId=Parts[3];
     FDnd5eSubclassSelector Parent; Parent.ClassName=Parts[1]; Parent.bHasClassSource=!Parts[2].IsEmpty(); Parent.ClassSourceId=Parts[2];
     Selector.Qualifier=FInstancedStruct::Make<FDnd5eSubclassSelector>(Parent);
    }
    else { return Fail(State,Codes::UnsupportedRequiredValue,Pointer,TEXT("Feature reprint grammar is not supported.")); }
    FDnd5eRecordRelationship Relationship; Relationship.Kind=Dnd5e::Record::Relationship::ReprintedAs;
    Relationship.SourceFormat=TEXT("5etools"); Relationship.SourceReference=V->AsString();
    if (Row.Category==Dnd5e::Category::Class) { Relationship.bHasTargetRecord=Dnd5e::Classes::TryMakeId(Row.Id.DatasetNamespace,Selector,Relationship.TargetRecordId); }
    Out.Relationships.Add(MoveTemp(Relationship)); Out.ReprintSelectors.Add(MoveTemp(Selector));
   }
  }
  if (const auto V=FindExactField(O,TEXT("primaryAbility"))) { if (!ReadPrimaryAbilities(V,AppendPointer(At,TEXT("primaryAbility")),Out.PrimaryAbilities,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("startingProficiencies")))
  { Out.bHasStartingProficiencies=true;if (!ReadProficiencyGrants(V,AppendPointer(At,TEXT("startingProficiencies")),Out.StartingProficiencies,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("multiclassing")))
  {
   Out.bHasMulticlassing=true;TSharedPtr<FJsonObject> M;const FString P=AppendPointer(At,TEXT("multiclassing"));
   if (!RequireObject(V,P,M,State)||!CheckAllowedKeys(*M,{TEXT("requirements"),TEXT("proficienciesGained")},P,State)) { return false; }
   if (const auto Requirements=FindExactField(*M,TEXT("requirements")))
   { Out.bHasMulticlassRequirements=true;if (!ReadAbilityRequirements(Requirements,AppendPointer(P,TEXT("requirements")),Out.MulticlassRequirements,State)) { return false; } }
   if (const auto Proficiencies=FindExactField(*M,TEXT("proficienciesGained")))
   { if (!ReadProficiencyGrants(Proficiencies,AppendPointer(P,TEXT("proficienciesGained")),Out.MulticlassProficiencies,State)) { return false; } }
  }
  if (const auto V=FindExactField(O,TEXT("optionalfeatureProgression")))
  { if (!ReadGrantProgressions(V,AppendPointer(At,TEXT("optionalfeatureProgression")),Dnd5e::Category::OptionalFeature,Out.GrantProgressions,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("featProgression")))
  { if (!ReadGrantProgressions(V,AppendPointer(At,TEXT("featProgression")),Dnd5e::Category::Feat,Out.GrantProgressions,State)) { return false; } }
  if (FindExactField(O,TEXT("itemMasteries"))) { Out.bHasItemMasteries=true;if (!ReadOptionalBool(O,TEXT("itemMasteries"),At,Out.bItemMasteries,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("itemMasteriesProgression")))
  { if (!ReadMasteryProgression(V,AppendPointer(At,TEXT("itemMasteriesProgression")),Out.GrantProgressions,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("startingEquipment")))
  { Out.bHasStartingEquipment=true;if (!ReadStartingEquipment(V,AppendPointer(At,TEXT("startingEquipment")),Out.StartingEquipment,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("additionalSpells")))
  { if (!ReadAdditionalSpells(V,AppendPointer(At,TEXT("additionalSpells")),Out.AdditionalSpells,State)) { return false; } }
  if (const auto V=FindExactField(O,TEXT("spellsKnownProgressionFixedByLevel")))
  { if (!ReadFixedSpellProgression(V,AppendPointer(At,TEXT("spellsKnownProgressionFixedByLevel")),Out.FixedKnownSpells,State)) { return false; } }
  if (FindExactField(O,TEXT("spellsKnownProgressionFixedAllowLowerLevel")))
  { Out.bHasFixedSpellsAllowLowerLevel=true;if (!ReadOptionalBool(O,TEXT("spellsKnownProgressionFixedAllowLowerLevel"),At,Out.bFixedSpellsAllowLowerLevel,State)) { return false; } }
  if (FindExactField(O,TEXT("isReprinted")))
  { Out.bHasIsReprinted=true;if (!ReadOptionalBool(O,TEXT("isReprinted"),At,Out.bIsReprinted,State)) { return false; } }
  if (!ReadSourceCitations(O,TEXT("otherSources"),At,Out.OtherSources,State)) { return false; }
  // Everything not converted to a dedicated field remains an explicit, located coverage gap.
  const TCHAR* Modeled[]={TEXT("name"),TEXT("source"),TEXT("page"),TEXT("shortName"),TEXT("className"),TEXT("classSource"),TEXT("subclassShortName"),TEXT("subclassSource"),TEXT("level"),TEXT("entries"),TEXT("edition"),TEXT("srd"),TEXT("srd52"),TEXT("basicRules"),TEXT("basicRules2024"),TEXT("hd"),TEXT("proficiency"),TEXT("spellcastingAbility"),TEXT("casterProgression"),TEXT("preparedSpells"),TEXT("preparedSpellsChange"),TEXT("subclassTitle"),TEXT("type"),TEXT("isSidekick"),TEXT("isClassFeatureVariant"),TEXT("header"),TEXT("consumes"),TEXT("cantripProgression"),TEXT("spellsKnownProgression"),TEXT("preparedSpellsProgression"),TEXT("spellsKnownProgressionFixed"),TEXT("classFeatures"),TEXT("subclassFeatures"),TEXT("classTableGroups"),TEXT("subclassTableGroups"),TEXT("fluff"),TEXT("hasFluff"),TEXT("hasFluffImages"),TEXT("reprintedAs"),TEXT("primaryAbility"),TEXT("startingProficiencies"),TEXT("multiclassing"),TEXT("optionalfeatureProgression"),TEXT("featProgression"),TEXT("itemMasteries"),TEXT("itemMasteriesProgression"),TEXT("startingEquipment"),TEXT("additionalSpells"),TEXT("spellsKnownProgressionFixedByLevel"),TEXT("spellsKnownProgressionFixedAllowLowerLevel"),TEXT("otherSources"),TEXT("isReprinted")};
  TArray<FString> Fields; for (const auto& Pair:O.Values) { Fields.Emplace(Pair.Key.Len(),*Pair.Key); } Fields.Sort();
  for (const auto& Field:Fields)
  {
   bool Known=false; for (const TCHAR* Name:Modeled) { if (Field.Equals(Name,ESearchCase::CaseSensitive)) { Known=true; break; } } if (Known) { continue; }
   FDnd5eClassPreservedField P; P.Field=Field; P.Metadata=MakeContentMetadata(AppendPointer(At,Field),State);
   if (!SerializeValue(FindExactField(O,*Field),P.SourceJson,AppendPointer(At,Field),State)) { return false; }
   Out.PreservedFields.Add(MoveTemp(P)); AddDiagnostic(State,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Classes.PreservedDeclaration"),AppendPointer(At,Field),TEXT("Class declaration retained; dedicated semantic modeling remains pending."));
  }
  return true;
 }
}

FDnd5eJsonClassReadResult FDnd5eJsonClassReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader; FDnd5eJsonClassReadResult Result; Result.Status=EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty() || Documents.Num()>1024) { FDnd5eDiagnostic D; D.Severity=EDnd5eDiagnosticSeverity::Error; D.Code=TEXT("Dnd5e.Classes.InvalidInput"); D.Message=TEXT("Supply 1 to 1024 documents."); Result.Diagnostics.Add(D); return Result; }
 const FKind Kinds[]={{TEXT("class"),Dnd5e::Category::Class},{TEXT("subclass"),Dnd5e::Category::Subclass},{TEXT("classFeature"),Dnd5e::Category::ClassFeature},{TEXT("subclassFeature"),Dnd5e::Category::SubclassFeature},{TEXT("classFluff"),Dnd5e::Category::Class,true},{TEXT("subclassFluff"),Dnd5e::Category::Subclass,true}};
 TArray<FRow> Rows; TMap<FString,int32> Indices; int64 Total=0;
 for (const auto& Document:Documents)
 {
  FReadState State{Document.Context,Document.JsonText,Result.Diagnostics,FString{}}; TSharedPtr<FJsonValue> Root; TSharedPtr<FJsonObject> Object;
  Total+=Document.JsonText.Len(); if (Total>67108864) { Fail(State,Codes::ResourceLimitExceeded,TEXT(""),TEXT("Class document aggregate limit exceeded.")); return Result; }
  if (!ValidateReadContext(State)||!ValidateDocumentText(State)||!PreflightJson(State)||!ParseJsonDocument(Root,State)||!RequireObject(Root,TEXT(""),Object,State)) { return Result; }
  for (const auto& Field:Object->Values)
  {
   const FString Name(Field.Key.Len(),*Field.Key); bool Known=Name.Equals(TEXT("_meta"),ESearchCase::CaseSensitive);
   for (const auto& Kind:Kinds) { Known|=Name.Equals(Kind.Field,ESearchCase::CaseSensitive); }
   if (!Known) { Fail(State,Codes::UnsupportedRequiredValue,AppendPointer(TEXT(""),Name),TEXT("Unsupported class document array.")); return Result; }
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
    if (!RequireObject((*Values)[Index],Row.Pointer,Row.Original,State)||!ReadIdentity(*Row.Original,Row.Pointer,Kind.Category,Row.Identity,State)||!Dnd5e::Classes::TryMakeId(Document.Context.DatasetNamespace,Row.Identity,Row.Id))
    { Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Invalid qualified class row identity.")); return Result; }
    const FString K=Key(Row.Id,Row.bFluff); if (Indices.Contains(K)) { Fail(State,Codes::InvalidFieldValue,Row.Pointer,TEXT("Duplicate class row identity.")); return Result; }
    Indices.Add(K,Rows.Num()); Rows.Add(MoveTemp(Row));
   }
  }
  if (!Recognized) { Fail(State,Codes::MissingRequiredField,TEXT(""),TEXT("No class arrays were selected.")); return Result; }
 }
 for (auto& Row:Rows) { if (!Resolve(Row,Rows,Indices,Result.Diagnostics,0)) { return Result; } }
 TArray<FDnd5eClassRecord> Candidate; int32 Copies=0,Attached=0,Unmatched=0;
 for (auto& Row:Rows)
 {
  if (Row.bFluff) { continue; } FDnd5eClassRecord Record;
  if (!Convert(Row,Record,Result.Diagnostics)) { return Result; }
  if (FindExactField(*Row.Original,TEXT("_copy"))) { ++Copies; }
  int32 SupplementIndex=INDEX_NONE;
  if (const auto* Found=Indices.Find(Key(Row.Id,true))) { SupplementIndex=*Found; }
  if (const auto Inline=FindExactField(*Row.Assembled,TEXT("fluff")))
  {
   FReadState State{Row.Document->Context,Row.Document->JsonText,Result.Diagnostics,Row.Identity.SourceId};
   TSharedPtr<FJsonObject> InlineObject;
   if (!RequireObject(Inline,AppendPointer(Row.Pointer,TEXT("fluff")),InlineObject,State)) { return Result; }
   const auto Reference=FindExactField(*InlineObject,TEXT("_subclassFluff"));
   if (Reference)
   {
    TSharedPtr<FJsonObject> Target; FDnd5eRecordSelector Selector; FDnd5eRecordId Id;
    if (!RequireObject(Reference,Row.Pointer,Target,State) || !ReadIdentity(*Target,Row.Pointer,Dnd5e::Category::Subclass,Selector,State) || !Dnd5e::Classes::TryMakeId(Row.Id.DatasetNamespace,Selector,Id)) { return Result; }
    if (const auto* Found=Indices.Find(Key(Id,true))) { SupplementIndex=*Found; }
    else { AddDiagnostic(State,EDnd5eDiagnosticSeverity::Warning,Codes::UnresolvedReference,AppendPointer(Row.Pointer,TEXT("fluff")),TEXT("Selected class lore target was not supplied.")); }
   }
   else
   {
    if (!ReadFluff(*InlineObject,AppendPointer(Row.Pointer,TEXT("fluff")),Record.SupplementaryContent,State)) { return Result; }
    Record.bHasSupplementaryContent=true;
   }
  }
  else if (SupplementIndex==INDEX_NONE)
  {
   int32 Base=Row.CopyIndex;
   while (Base!=INDEX_NONE)
   {
    if (const auto* Found=Indices.Find(Key(Rows[Base].Id,true))) { SupplementIndex=*Found; break; }
    Base=Rows[Base].CopyIndex;
   }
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
 FDnd5eClassCatalog Validation; TArray<FDnd5eDiagnostic> Issues;
 if (!Validation.ReplaceRecords(Candidate,Issues)) { Result.Diagnostics.Append(Issues); return Result; }
 Result.Records=MoveTemp(Candidate); Result.CopiesResolved=Copies; Result.SupplementsAttached=Attached; Result.UnmatchedSupplements=Unmatched; Result.Status=EDnd5eJsonReadStatus::Success; return Result;
}
