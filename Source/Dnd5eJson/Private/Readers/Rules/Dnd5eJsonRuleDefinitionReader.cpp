#include "Readers/Rules/Dnd5eJsonRuleDefinitionReader.h"
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Catalog/Rules/Dnd5eRuleDefinitionCatalog.h"
#include "Rules/Dnd5eVariantRuleDetails.h"
#include "Dnd5eTags.h"

namespace
{
 using namespace Dnd5eJsonReader;
 struct FArrayKind { const TCHAR* Field; FGameplayTag Category; bool bSupplement = false; };
 struct FSupplement { FDnd5eRecordId Id; FDnd5eSupplementaryContent Content; FDnd5eRecordProvenance Origin; };

 bool ReadStringList(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer, TArray<FString>& Out, FReadState& State)
 {
  const auto Value = FindExactField(Object, Key); if (!Value) { return true; }
  const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
  if (!RequireArray(Value, AppendPointer(Pointer, Key), Rows, State)) { return false; }
  for (int32 Index = 0; Index < Rows->Num(); ++Index)
  {
   const auto& Row = (*Rows)[Index];
   if (Row->Type != EJson::String || !IsValidIdentityText(Row->AsString()))
   { return Fail(State, Codes::InvalidFieldValue, AppendPointer(AppendPointer(Pointer, Key), FString::FromInt(Index)), TEXT("Expected a nonblank string.")); }
   Out.Add(Row->AsString());
  }
  return true;
 }

 bool ReadFonts(const FJsonObject& Object, const FString& Pointer, TArray<FDnd5eMediaReference>& Out, FReadState& State)
 {
  TArray<FString> Paths;
  if (!ReadStringList(Object, TEXT("fonts"), Pointer, Paths, State)) { return false; }
  for (int32 Index = 0; Index < Paths.Num(); ++Index)
  {
   if (!Dnd5eMedia::IsDatasetRelativePath(Paths[Index]))
   { return Fail(State, Codes::InvalidFieldValue, AppendPointer(AppendPointer(Pointer, TEXT("fonts")), FString::FromInt(Index)), TEXT("Font path must stay relative to the dataset.")); }
   FDnd5eMediaReference Font; Font.Kind = EDnd5eMediaReferenceKind::DatasetRelative; Font.RelativePath = Paths[Index]; Out.Add(MoveTemp(Font));
  }
  return true;
 }

 bool ReadOptionalText(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer, FString& Out, FReadState& State)
 { return !FindExactField(Object, Key) || ReadRequiredString(Object, Key, Pointer, Out, State); }

 bool ReadSelector(const FString& Text, FGameplayTag Category, const FString& Pointer, FDnd5eRecordSelector& Out, FReadState& State)
 {
  TArray<FString> Parts; Text.ParseIntoArray(Parts, TEXT("|"), false);
  if (Parts.IsEmpty() || Parts.Num() > 2 || !IsValidIdentityText(Parts[0]) ||
   (Parts.Num() == 2 && !Parts[1].IsEmpty() && !IsValidIdentityText(Parts[1])))
  { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Expected name or name|source.")); }
  Out.Category = Category; Out.Name = Parts[0].TrimStartAndEnd();
  Out.bHasSource = Parts.Num() == 2 && !Parts[1].TrimStartAndEnd().IsEmpty();
  if (Out.bHasSource) { Out.SourceId = Parts[1].TrimStartAndEnd(); }
  return true;
 }

 bool ReadDetails(const FJsonObject& Object, const FString& Pointer, FDnd5eRuleDefinition& Record, FReadState& State)
 {
  const auto Category = Record.Header.RecordId.Category;
  if (Category == Dnd5e::Category::Rule)
  {
   FDnd5eVariantRuleDetails Details;
   using Kind = EDnd5eVariantRuleType;
   if (Record.Description.IsEmpty())
   { return Fail(State, Codes::MissingRequiredField, AppendPointer(Pointer, TEXT("entries")), TEXT("A variant rule needs nonempty entries.")); }
   if (FindExactField(Object, TEXT("ruleType")))
   {
    FString Code;
    if (!ReadRequiredString(Object, TEXT("ruleType"), Pointer, Code, State)) { return false; }
    static const TMap<FString, Kind> CodesByName = {
     {TEXT("C"), Kind::Core}, {TEXT("O"), Kind::Optional}, {TEXT("P"), Kind::Prerelease}, {TEXT("V"), Kind::Variant},
     {TEXT("VO"), Kind::VariantOptional}, {TEXT("VV"), Kind::VariantVariant}, {TEXT("U"), Kind::Unknown}};
    const auto* Found = CodesByName.Find(Code);
    if (!Found || !Code.Equals(Code.ToUpper(), ESearchCase::CaseSensitive)) { return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("ruleType")), TEXT("Unrecognized rule type.")); }
    Details.RuleType = *Found;
   }
   if (FindExactField(Object, TEXT("type")))
   {
    FString Type;
    if (!ReadRequiredString(Object, TEXT("type"), Pointer, Type, State)) { return false; }
    if (Type.Equals(TEXT("entries"), ESearchCase::CaseSensitive)) { Details.Layout = EDnd5eVariantRuleLayout::Entries; }
    else if (Type.Equals(TEXT("section"), ESearchCase::CaseSensitive)) { Details.Layout = EDnd5eVariantRuleLayout::Section; }
    else { return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("type")), TEXT("Expected entries or section.")); }
   }
   Record.Details = FInstancedStruct::Make<FDnd5eVariantRuleDetails>(Details);
  }
  else if (Category == Dnd5e::Category::Action)
  {
   FDnd5eActionDefinitionDetails Details;
   if (const auto Time = FindExactField(Object, TEXT("time")))
   {
    Details.bHasTiming = true;
    const TArray<TSharedPtr<FJsonValue>>* Times = nullptr;
    if (!RequireArray(Time, AppendPointer(Pointer, TEXT("time")), Times, State)) { return false; }
    if (Times->IsEmpty()) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("time")), TEXT("Declared timing needs at least one alternative.")); }
    for (int32 Index = 0; Index < Times->Num(); ++Index)
    {
     const auto& Value = (*Times)[Index]; const FString At = AppendPointer(AppendPointer(Pointer, TEXT("time")), FString::FromInt(Index));
     FDnd5eActionTiming Entry;
     if (Value->Type == EJson::String)
     {
      if (!IsValidIdentityText(Value->AsString())) { return Fail(State, Codes::InvalidFieldValue, At, TEXT("Special timing text must be nonblank.")); }
      Entry.Special = Value->AsString();
     }
     else if (!ReadActivationTimeValue(Value, At, Entry.Time, State)) { return false; }
     Details.Times.Add(MoveTemp(Entry));
    }
   }
   TArray<FString> Related;
   if (!ReadStringList(Object, TEXT("seeAlsoAction"), Pointer, Related, State)) { return false; }
   for (int32 Index = 0; Index < Related.Num(); ++Index)
   {
    FDnd5eRecordSelector Selector;
    if (!ReadSelector(Related[Index], Dnd5e::Category::Action, AppendPointer(AppendPointer(Pointer, TEXT("seeAlsoAction")), FString::FromInt(Index)), Selector, State)) { return false; }
    Details.RelatedActions.Add(MoveTemp(Selector));
   }
   FString Variant;
   if (!ReadOptionalText(Object, TEXT("fromVariant"), Pointer, Variant, State)) { return false; }
   if (!Variant.IsEmpty())
   {
    Details.bHasVariantRule = true;
    if (!ReadSelector(Variant, Dnd5e::Category::Rule, AppendPointer(Pointer, TEXT("fromVariant")), Details.VariantRule, State)) { return false; }
   }
   Record.Details = FInstancedStruct::Make<FDnd5eActionDefinitionDetails>(MoveTemp(Details));
  }
  else if (Category == Dnd5e::Category::Skill)
  {
   FString Ability;
   if (!ReadRequiredString(Object, TEXT("ability"), Pointer, Ability, State)) { return false; }
   FDnd5eSkillDefinitionDetails Details;
   const struct { const TCHAR* Name; FGameplayTag Tag; } Abilities[] = {
    {TEXT("str"), Dnd5e::Ability::Strength}, {TEXT("dex"), Dnd5e::Ability::Dexterity}, {TEXT("con"), Dnd5e::Ability::Constitution},
    {TEXT("int"), Dnd5e::Ability::Intelligence}, {TEXT("wis"), Dnd5e::Ability::Wisdom}, {TEXT("cha"), Dnd5e::Ability::Charisma}};
   for (const auto& Known : Abilities) { if (Ability.Equals(Known.Name, ESearchCase::CaseSensitive)) { Details.Ability = Known.Tag; break; } }
   if (!Details.Ability.IsValid()) { return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("ability")), TEXT("Unknown skill ability.")); }
   Record.Details = FInstancedStruct::Make<FDnd5eSkillDefinitionDetails>(Details);
  }
  else if (Category == Dnd5e::Category::Disease)
  {
   FDnd5eDiseaseDefinitionDetails Details;
   if (!ReadOptionalText(Object, TEXT("type"), Pointer, Details.Type, State)) { return false; }
   Record.Details = FInstancedStruct::Make<FDnd5eDiseaseDefinitionDetails>(MoveTemp(Details));
  }
  else if (Category == Dnd5e::Category::Language)
  {
   FDnd5eLanguageDefinitionDetails Details;
   if (!ReadOptionalText(Object, TEXT("type"), Pointer, Details.Type, State) || !ReadOptionalText(Object, TEXT("script"), Pointer, Details.Script, State) ||
    !ReadStringList(Object, TEXT("dialects"), Pointer, Details.Dialects, State) || !ReadFonts(Object, Pointer, Details.Fonts, State)) { return false; }
   if (!Details.Script.IsEmpty() && !Details.Script.Equals(TEXT("none"), ESearchCase::CaseSensitive))
   { Details.ScriptSelector.Category = Dnd5e::Category::LanguageScript; Details.ScriptSelector.Name = Details.Script; }
   FString Origin;
   if (!ReadOptionalText(Object, TEXT("origin"), Pointer, Origin, State) || !ReadInlines(Origin, AppendPointer(Pointer, TEXT("origin")), Details.Origin, State)) { return false; }
   TArray<FString> Speakers;
   if (!ReadStringList(Object, TEXT("typicalSpeakers"), Pointer, Speakers, State)) { return false; }
   for (int32 Index = 0; Index < Speakers.Num(); ++Index)
   {
    FDnd5eContentBlock Block;
    if (!ReadContent(MakeShared<FJsonValueString>(Speakers[Index]), AppendPointer(AppendPointer(Pointer, TEXT("typicalSpeakers")), FString::FromInt(Index)), Block, State)) { return false; }
    Details.TypicalSpeakers.Add(MoveTemp(Block));
   }
   Record.Details = FInstancedStruct::Make<FDnd5eLanguageDefinitionDetails>(MoveTemp(Details));
  }
  else if (Category == Dnd5e::Category::LanguageScript)
  {
   FDnd5eLanguageScriptDefinitionDetails Details;
   if (!ReadFonts(Object, Pointer, Details.Fonts, State)) { return false; }
   Record.Details = FInstancedStruct::Make<FDnd5eLanguageScriptDefinitionDetails>(MoveTemp(Details));
  }
  return true;
 }

 bool ReadRow(const TSharedPtr<FJsonValue>& SourceValue, const FString& Pointer, FGameplayTag Category,
  bool bSupplement, FDnd5eRuleDefinition& Record, FReadState& State)
 {
  TSharedPtr<FJsonObject> Object;
  if (!RequireObject(SourceValue, Pointer, Object, State)) { return false; }
  if (Category == Dnd5e::Category::Rule && FindExactField(*Object, TEXT("_versions")))
  { return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("_versions")), TEXT("Version expansion is unavailable for variant rules.")); }
  if (FindExactField(*Object, TEXT("_copy"))) { return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("_copy")), TEXT("Rule definition copy assembly is not implemented.")); }
  FDnd5eRecordProvenance Origin;
  if (!ReadRequiredString(*Object, TEXT("name"), Pointer, Record.Header.DisplayName, State) ||
   !ReadRequiredString(*Object, TEXT("source"), Pointer, Origin.SourceId, State) ||
   !ValidateIdentityText(Record.Header.DisplayName, AppendPointer(Pointer, TEXT("name")), State) ||
   !ValidateIdentityText(Origin.SourceId, AppendPointer(Pointer, TEXT("source")), State)) { return false; }
  if (!Dnd5e::Rules::TryMakeId(State.Context.DatasetNamespace, Category, Record.Header.DisplayName, Origin.SourceId, Record.Header.RecordId))
  { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Definition identity exceeds the supported identity contract.")); }
  State.SourceId = Origin.SourceId;
  Origin.RelativeFilePath = State.Context.RelativeFilePath; Origin.JsonPointer = Pointer;
  if (const auto Page = FindExactField(*Object, TEXT("page")))
  { if (!ReadPage(Page, AppendPointer(Pointer, TEXT("page")), Origin.Page, State)) { return false; } }
  if (!ReadSourceMemberships(*Object, Pointer, Origin.Memberships, State) ||
   !SerializeValue(SourceValue, Origin.AdditionalMetadataJson, Pointer, State)) { return false; }
  Record.SourceRecordJson = Origin.AdditionalMetadataJson;
  Record.Header.Provenance.Add(MoveTemp(Origin));
  if (const auto Entries = FindExactField(*Object, TEXT("entries")))
  { if (!ReadBlocks(Entries, AppendPointer(Pointer, TEXT("entries")), Record.Description, State)) { return false; } }
  if (bSupplement)
  {
   Record.bHasSupplementaryContent = true;
   Record.SupplementaryContent.Entries = MoveTemp(Record.Description);
   if (const auto Images = FindExactField(*Object, TEXT("images")))
   { if (!ReadSupplementaryImages(Images, AppendPointer(Pointer, TEXT("images")), Record.SupplementaryContent.Images, State)) { return false; } }
   return CheckAllowedKeys(*Object, {TEXT("name"), TEXT("source"), TEXT("page"), TEXT("entries"), TEXT("images")}, Pointer, State);
  }
  if (!ReadDetails(*Object, Pointer, Record, State) || !ReadSourceCitations(*Object, TEXT("otherSources"), Pointer, Record.OtherSources, State) ||
   !ReadSourceCitations(*Object, TEXT("additionalSources"), Pointer, Record.AdditionalSources, State)) { return false; }
  if (const auto Reprints = FindExactField(*Object, TEXT("reprintedAs")))
  {
   const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
   if (!RequireArray(Reprints, AppendPointer(Pointer, TEXT("reprintedAs")), Rows, State)) { return false; }
   if (Category == Dnd5e::Category::Rule && (Rows->IsEmpty() || Rows->Num() > 1024))
   { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("reprintedAs")), TEXT("Expected 1 to 1024 reprints.")); }
   for (int32 Index = 0; Index < Rows->Num(); ++Index)
   {
    const auto& Value = (*Rows)[Index]; FDnd5eRecordSelector Selector;
    const FString At = AppendPointer(AppendPointer(Pointer, TEXT("reprintedAs")), FString::FromInt(Index));
    FString SourceReference;
    if (Value->Type == EJson::String)
    {
     SourceReference = Value->AsString();
     if (!ReadSelector(SourceReference, Category, At, Selector, State)) { return false; }
    }
    else
    {
     TSharedPtr<FJsonObject> Reprint; FString Uid, Tag, Display;
     if (!RequireObject(Value, At, Reprint, State) || !CheckAllowedKeys(*Reprint, {TEXT("uid"), TEXT("tag")}, At, State) ||
      !ReadRequiredString(*Reprint, TEXT("uid"), At, Uid, State) || !ReadRequiredString(*Reprint, TEXT("tag"), At, Tag, State)) { return false; }
     TArray<FString> Parts; Uid.ParseIntoArray(Parts, TEXT("|"), false);
     if ((Category == Dnd5e::Category::Rule && Parts.Num() != 2) || !TryReadRecordSelector(Tag, Parts, Selector, Display)) { return Fail(State, Codes::UnsupportedRequiredValue, At, TEXT("Unsupported reprint selector grammar.")); }
     if (!SerializeValue(Value, SourceReference, At, State)) { return false; }
    }
    FDnd5eRecordRelationship Link; Link.Kind = Dnd5e::Record::Relationship::ReprintedAs;
    Link.SourceFormat = TEXT("5etools"); Link.SourceReference = SourceReference;
    Link.bHasTargetRecord = Dnd5e::Rules::TryMakeReprintId(State.Context.DatasetNamespace, Selector, Link.TargetRecordId);
    if (Category == Dnd5e::Category::Rule && (!Link.bHasTargetRecord || Link.TargetRecordId == Record.Header.RecordId ||
     (Selector.Category != Dnd5e::Category::Rule && Selector.Category != Dnd5e::Category::Hazard)))
    { return Fail(State, Codes::InvalidFieldValue, At, TEXT("Expected another source-qualified variant rule or hazard.")); }
    if (!Link.bHasTargetRecord) { AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::UnresolvedReference, At, TEXT("Reprint selector retained; source or target domain remains unresolved.")); }
    Record.Relationships.Add(MoveTemp(Link)); Record.ReprintSelectors.Add(MoveTemp(Selector));
   }
  }
  for (const TCHAR* Hint : {TEXT("hasFluff"), TEXT("hasFluffImages")})
  {
   const auto Value = FindExactField(*Object, Hint); if (!Value) { continue; }
   bool HintValue = false; if (!ReadOptionalBool(*Object, Hint, Pointer, HintValue, State)) { return false; }
   auto& Availability = FCString::Strcmp(Hint, TEXT("hasFluff")) == 0 ? Record.SupplementaryTextHint : Record.SupplementaryImagesHint;
   Availability = HintValue ? EDnd5eDataAvailability::Present : EDnd5eDataAvailability::Absent;
  }
  TSet<FString> Known = {TEXT("name"), TEXT("source"), TEXT("page"), TEXT("entries"), TEXT("srd"), TEXT("srd52"),
   TEXT("basicRules"), TEXT("basicRules2024"), TEXT("reprintedAs"), TEXT("otherSources"), TEXT("additionalSources"), TEXT("hasFluff"), TEXT("hasFluffImages")};
  if (Category == Dnd5e::Category::Rule) { Known.Append({TEXT("type"), TEXT("ruleType")}); }
  else if (Category == Dnd5e::Category::Action) { Known.Append({TEXT("time"), TEXT("seeAlsoAction"), TEXT("fromVariant")}); }
  else if (Category == Dnd5e::Category::Skill) { Known.Add(TEXT("ability")); }
  else if (Category == Dnd5e::Category::Disease) { Known.Add(TEXT("type")); }
  else if (Category == Dnd5e::Category::Language) { Known.Append({TEXT("type"), TEXT("script"), TEXT("origin"), TEXT("typicalSpeakers"), TEXT("dialects"), TEXT("fonts")}); }
  else if (Category == Dnd5e::Category::LanguageScript) { Known.Add(TEXT("fonts")); }
  TArray<FString> Keys; for (const auto& Pair : Object->Values) { Keys.Emplace(Pair.Key.Len(), *Pair.Key); } Keys.Sort();
  for (const auto& Key : Keys)
  {
   bool bKnown = false;
   for (const auto& Field : Known) { if (Key.Equals(Field, ESearchCase::CaseSensitive)) { bKnown = true; break; } }
   if (!bKnown) { AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::PreservedUnsupportedMetadata,
    AppendPointer(Pointer, Key), TEXT("Unmodeled definition field retained in SourceRecordJson.")); }
  }
  return true;
 }
}

FDnd5eJsonRuleDefinitionReadResult FDnd5eJsonRuleDefinitionReader::Read(const FDnd5eJsonDocument& Document) { return ReadDocuments({Document}); }

FDnd5eJsonRuleDefinitionReadResult FDnd5eJsonRuleDefinitionReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonReader;
 FDnd5eJsonRuleDefinitionReadResult Result; Result.Status = EDnd5eJsonReadStatus::Failure;
 if (Documents.IsEmpty() || Documents.Num() > 1024)
 {
  auto& D = Result.Diagnostics.AddDefaulted_GetRef(); D.Severity = EDnd5eDiagnosticSeverity::Error; D.Code = TEXT("Dnd5e.Rules.InvalidDocuments"); D.Message = TEXT("Supply 1 to 1024 definition documents."); return Result;
 }
 const FArrayKind Arrays[] = {
  {TEXT("variantrule"), Dnd5e::Category::Rule},
  {TEXT("condition"), Dnd5e::Category::Condition}, {TEXT("disease"), Dnd5e::Category::Disease}, {TEXT("status"), Dnd5e::Category::Status},
  {TEXT("action"), Dnd5e::Category::Action}, {TEXT("skill"), Dnd5e::Category::Skill}, {TEXT("sense"), Dnd5e::Category::Sense},
  {TEXT("language"), Dnd5e::Category::Language}, {TEXT("languageScript"), Dnd5e::Category::LanguageScript},
  {TEXT("conditionFluff"), Dnd5e::Category::Condition, true}, {TEXT("diseaseFluff"), Dnd5e::Category::Disease, true},
  {TEXT("statusFluff"), Dnd5e::Category::Status, true}, {TEXT("actionFluff"), Dnd5e::Category::Action, true},
  {TEXT("skillFluff"), Dnd5e::Category::Skill, true}, {TEXT("senseFluff"), Dnd5e::Category::Sense, true}, {TEXT("languageFluff"), Dnd5e::Category::Language, true}};
 TArray<FDnd5eRuleDefinition> Candidate; TArray<FSupplement> Supplements; TSet<FDnd5eRecordId> Ids, SupplementIds;
 int64 TotalChars = 0;
 for (const auto& Document : Documents)
 {
  FReadState State{Document.Context, Document.JsonText, Result.Diagnostics, FString{}};
  TotalChars += Document.JsonText.Len();
  if (TotalChars > 67108864) { Fail(State, Codes::ResourceLimitExceeded, TEXT(""), TEXT("Definition documents exceed the aggregate character limit.")); return Result; }
  TSharedPtr<FJsonValue> Root; TSharedPtr<FJsonObject> Object;
  if (!ValidateReadContext(State) || !ValidateDocumentText(State) || !PreflightJson(State) || !ParseJsonDocument(Root, State) || !RequireObject(Root, TEXT(""), Object, State)) { return Result; }
  for (const auto& Field : Object->Values)
  {
   const FString Key(Field.Key.Len(), *Field.Key);
   if (Key.Equals(TEXT("_meta"), ESearchCase::CaseSensitive)) { continue; }
   bool Known = false;
   for (const auto& Array : Arrays) { if (Key.Equals(Array.Field, ESearchCase::CaseSensitive)) { Known = true; break; } }
   if (!Known) { Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(TEXT(""), Key), TEXT("Unsupported document array; select only shared rule definition inputs.")); return Result; }
  }
  bool Recognized = false;
  for (const auto& Array : Arrays)
  {
   const auto Value = FindExactField(*Object, Array.Field); if (!Value) { continue; } Recognized = true;
   const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
   if (!RequireArray(Value, AppendPointer(TEXT(""), Array.Field), Rows, State)) { return Result; }
   for (int32 Index = 0; Index < Rows->Num(); ++Index)
   {
    const FString Pointer = AppendPointer(AppendPointer(TEXT(""), Array.Field), FString::FromInt(Index));
    if (Candidate.Num() + Supplements.Num() >= 100000) { Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Too many definition rows.")); return Result; }
    FDnd5eRuleDefinition Record;
    if (!ReadRow((*Rows)[Index], Pointer, Array.Category, Array.bSupplement, Record, State)) { return Result; }
    auto& Seen = Array.bSupplement ? SupplementIds : Ids;
    if (Seen.Contains(Record.Header.RecordId)) { Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Duplicate definition or supplement identity.")); return Result; }
    Seen.Add(Record.Header.RecordId);
    if (Array.bSupplement) { Supplements.Add({Record.Header.RecordId, MoveTemp(Record.SupplementaryContent), MoveTemp(Record.Header.Provenance[0])}); }
    else { Candidate.Add(MoveTemp(Record)); }
   }
  }
  if (!Recognized) { Fail(State, Codes::MissingRequiredField, TEXT(""), TEXT("No supported rule definition array is present.")); return Result; }
 }
 TMap<FDnd5eRecordId, int32> Indices;
 for (int32 Index = 0; Index < Candidate.Num(); ++Index) { Indices.Add(Candidate[Index].Header.RecordId, Index); }
 int32 Attached = 0, Unmatched = 0;
 for (auto& Supplement : Supplements)
 {
  if (const int32* Index = Indices.Find(Supplement.Id))
  {
   Candidate[*Index].bHasSupplementaryContent = true; Candidate[*Index].SupplementaryContent = MoveTemp(Supplement.Content);
   Candidate[*Index].Header.Provenance.Add(MoveTemp(Supplement.Origin)); ++Attached;
  }
  else
  {
   ++Unmatched; auto& D = Result.Diagnostics.AddDefaulted_GetRef(); D.Severity = EDnd5eDiagnosticSeverity::Warning;
   D.Code = TEXT("Dnd5e.Rules.UnmatchedSupplement"); D.Message = TEXT("Supplement has no selected primary definition.");
   D.RelativeFilePath = Supplement.Origin.RelativeFilePath; D.JsonPointer = Supplement.Origin.JsonPointer;
  }
 }
 FDnd5eRuleDefinitionCatalog Validation; TArray<FDnd5eDiagnostic> ValidationIssues;
 if (!Validation.ReplaceDefinitions(Candidate, ValidationIssues)) { Result.Diagnostics.Append(ValidationIssues); return Result; }
 Result.Definitions = MoveTemp(Candidate); Result.AttachedSupplements = Attached; Result.UnmatchedSupplements = Unmatched;
 Result.Status = EDnd5eJsonReadStatus::Success; return Result;
}
