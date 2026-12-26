#include "Catalog/Rules/Dnd5eRuleDefinitionCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Rules/Dnd5eVariantRuleDetails.h"
#include "Dnd5eTags.h"

namespace
{
 bool ValidSelector(const FDnd5eRecordSelector& Selector)
 {
  FString Name, Source;
  return Dnd5e::IdentityInternal::NormalizeIdPart(Selector.Name, true, Name) && !Selector.Qualifier.IsValid() &&
   (!Selector.bHasSource || Dnd5e::IdentityInternal::NormalizeIdPart(Selector.SourceId, true, Source));
 }
 bool ValidateDetails(const FDnd5eRuleDefinition& Record)
 {
  if (!Dnd5e::Rules::HasValidDetails(Record)) { return false; }
  if (const auto* Rule = Record.Details.GetPtr<FDnd5eVariantRuleDetails>())
  {
   if (Rule->RuleType > EDnd5eVariantRuleType::Unknown || Rule->Layout > EDnd5eVariantRuleLayout::Section ||
    Record.Description.IsEmpty() || Record.ReprintSelectors.Num() != Record.Relationships.Num() || Record.ReprintSelectors.Num() > 1024) { return false; }
   for (int32 I = 0; I < Record.ReprintSelectors.Num(); ++I)
   {
    const auto& Target = Record.ReprintSelectors[I];
    const auto& Link = Record.Relationships[I];
    FDnd5eRecordId Expected;
    if ((Target.Category != Dnd5e::Category::Rule && Target.Category != Dnd5e::Category::Hazard) ||
     !Dnd5e::Rules::TryMakeReprintId(Record.Header.RecordId.DatasetNamespace, Target, Expected) || Expected == Record.Header.RecordId ||
     Link.Kind != Dnd5e::Record::Relationship::ReprintedAs || !Link.bHasTargetRecord || Link.TargetRecordId != Expected) { return false; }
   }
  }
  if (const auto* Skill = Record.Details.GetPtr<FDnd5eSkillDefinitionDetails>())
  {
   const auto Ability = Skill->Ability;
   if (Ability != Dnd5e::Ability::Strength && Ability != Dnd5e::Ability::Dexterity && Ability != Dnd5e::Ability::Constitution &&
    Ability != Dnd5e::Ability::Intelligence && Ability != Dnd5e::Ability::Wisdom && Ability != Dnd5e::Ability::Charisma) { return false; }
  }
  if (const auto* Action = Record.Details.GetPtr<FDnd5eActionDefinitionDetails>())
  {
   if (Action->bHasTiming && Action->Times.IsEmpty()) { return false; }
   if (!Action->bHasTiming && !Action->Times.IsEmpty()) { return false; }
   for (const auto& Entry : Action->Times)
   {
    if (!Entry.Special.IsEmpty())
    {
     if (Entry.Special.TrimStartAndEnd().IsEmpty() || Entry.Time.Unit.IsValid() || Entry.Time.Quantity != 0) { return false; }
    }
    else
    {
     const auto Unit = Entry.Time.Unit;
     if (Unit != Dnd5e::Activation::Time::Action && Unit != Dnd5e::Activation::Time::BonusAction &&
      Unit != Dnd5e::Activation::Time::Reaction && Unit != Dnd5e::Activation::Time::Round &&
      Unit != Dnd5e::Activation::Time::Minute && Unit != Dnd5e::Activation::Time::Hour && Unit != Dnd5e::Activation::Time::Special) { return false; }
     if (Entry.Time.Quantity < (Unit == Dnd5e::Activation::Time::Special ? 0 : 1)) { return false; }
     if (!UDnd5eContentValidationLibrary::ValidateContent(Record.Header.RecordId, Entry.Time.Condition).bValid ||
      !UDnd5eContentValidationLibrary::ValidateContent(Record.Header.RecordId, Entry.Time.Note).bValid) { return false; }
    }
   }
   for (const auto& Selector : Action->RelatedActions)
   {
    if (Selector.Category != Dnd5e::Category::Action || !ValidSelector(Selector)) { return false; }
   }
   if (Action->bHasVariantRule && (Action->VariantRule.Category != Dnd5e::Category::Rule || !ValidSelector(Action->VariantRule))) { return false; }
  }
  const TArray<FDnd5eMediaReference>* Fonts = nullptr;
  if (const auto* Script = Record.Details.GetPtr<FDnd5eLanguageScriptDefinitionDetails>()) { Fonts = &Script->Fonts; }
  if (const auto* Language = Record.Details.GetPtr<FDnd5eLanguageDefinitionDetails>())
  {
   Fonts = &Language->Fonts;
   if (!Language->Script.IsEmpty() && !Language->Script.Equals(TEXT("none"), ESearchCase::CaseSensitive) &&
    (Language->ScriptSelector.Category != Dnd5e::Category::LanguageScript || !ValidSelector(Language->ScriptSelector) ||
     !Language->ScriptSelector.Name.Equals(Language->Script, ESearchCase::CaseSensitive))) { return false; }
   if (!UDnd5eContentValidationLibrary::ValidateContent(Record.Header.RecordId, Language->TypicalSpeakers).bValid) { return false; }
   FDnd5eParagraphContent Paragraph; Paragraph.Inlines = Language->Origin;
   FDnd5eContentBlock Origin; Origin.Kind = Dnd5e::Content::Block::Paragraph;
   Origin.Payload = FInstancedStruct::Make<FDnd5eParagraphContent>(MoveTemp(Paragraph));
   if (!UDnd5eContentValidationLibrary::ValidateContent(Record.Header.RecordId, {Origin}).bValid) { return false; }
  }
  if (Fonts)
  {
   for (const auto& Font : *Fonts)
   {
    if (Font.Kind != EDnd5eMediaReferenceKind::DatasetRelative || !Dnd5eMedia::IsDatasetRelativePath(Font.RelativePath)) { return false; }
   }
  }
  return true;
 }
}

bool FDnd5eRuleDefinitionCatalog::ReplaceDefinitions(const TArray<FDnd5eRuleDefinition>& Definitions, TArray<FDnd5eDiagnostic>& Diagnostics)
{
 Diagnostics.Reset();
 const auto Fail = [&Diagnostics](const TCHAR* Code, const TCHAR* Message)
 {
  auto& D = Diagnostics.AddDefaulted_GetRef(); D.Severity = EDnd5eDiagnosticSeverity::Error; D.Code = Code; D.Message = Message; return false;
 };
 if (Definitions.Num() > 100000) { return Fail(TEXT("Dnd5e.Rules.ResourceLimitExceeded"), TEXT("At most 100000 rule definitions are supported.")); }
 TMap<FDnd5eRecordId, int32> Candidate;
 for (int32 Index = 0; Index < Definitions.Num(); ++Index)
 {
  const auto& R = Definitions[Index]; FDnd5eRecordId Expected;
  if (R.Header.Provenance.IsEmpty() || !Dnd5e::Rules::TryMakeId(R.Header.RecordId.DatasetNamespace, R.Header.RecordId.Category,
   R.Header.DisplayName, R.Header.Provenance[0].SourceId, Expected) || Expected != R.Header.RecordId || !ValidateDetails(R))
  { return Fail(TEXT("Dnd5e.Rules.InvalidDefinition"), TEXT("Definition identity or category details are invalid.")); }
  if (Candidate.Contains(Expected)) { return Fail(TEXT("Dnd5e.Rules.DuplicateId"), TEXT("Duplicate rule definition ID.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Expected, R.Description).bValid ||
   (R.bHasSupplementaryContent && (!UDnd5eContentValidationLibrary::ValidateContent(Expected, R.SupplementaryContent.Entries).bValid ||
    !UDnd5eContentValidationLibrary::ValidateContent(Expected, R.SupplementaryContent.Images).bValid)))
  { return Fail(TEXT("Dnd5e.Rules.InvalidContent"), TEXT("Definition Content is invalid.")); }
  Candidate.Add(Expected, Index);
 }
 TMap<FDnd5eRecordId, TArray<FDnd5eRecordId>> Previous;
 for (const auto& R : Definitions)
 {
  TSet<FDnd5eRecordId> Seen;
  for (const auto& Link : R.Relationships)
  {
   if (Link.Kind != Dnd5e::Record::Relationship::ReprintedAs || !Link.bHasTargetRecord || !Candidate.Contains(Link.TargetRecordId) ||
    R.Header.RecordId.DatasetNamespace != Link.TargetRecordId.DatasetNamespace || Seen.Contains(Link.TargetRecordId)) { continue; }
   Seen.Add(Link.TargetRecordId);
   Previous.FindOrAdd(Link.TargetRecordId).Add(R.Header.RecordId);
  }
 }
 Records = Definitions; Indices = MoveTemp(Candidate); PriorPrintings = MoveTemp(Previous); return true;
}

bool FDnd5eRuleDefinitionCatalog::TryGetDefinition(const FDnd5eRecordId& Id, FDnd5eRuleDefinition& Out) const
{
 Out = {}; const auto* Index = Indices.Find(Id); if (!Index) { return false; } Out = Records[*Index]; return true;
}

TArray<FDnd5eRecordId> FDnd5eRuleDefinitionCatalog::QueryIds(const FString& DatasetNamespace, FGameplayTag Category, const FString& SourceId, const FString& Name) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R : Records)
 {
  if ((!DatasetNamespace.IsEmpty() && !R.Header.RecordId.DatasetNamespace.Equals(DatasetNamespace, ESearchCase::CaseSensitive)) ||
   (Category.IsValid() && R.Header.RecordId.Category != Category) ||
   (!SourceId.IsEmpty() && !R.Header.Provenance[0].SourceId.TrimStartAndEnd().Equals(SourceId.TrimStartAndEnd(), ESearchCase::IgnoreCase)) ||
   (!Name.IsEmpty() && !R.Header.DisplayName.TrimStartAndEnd().Equals(Name.TrimStartAndEnd(), ESearchCase::IgnoreCase))) { continue; }
  Out.Add(R.Header.RecordId);
 }
 return Out;
}

EDnd5eRuleDefinitionMatchStatus FDnd5eRuleDefinitionCatalog::MatchSelector(const FString& DatasetNamespace,
 const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const
{
 Candidates.Reset();
 if (!Dnd5e::Rules::IsDefinitionCategory(Selector.Category)) { return EDnd5eRuleDefinitionMatchStatus::UnsupportedCategory; }
 FString Scope;
 if (!Dnd5e::IdentityInternal::NormalizeIdPart(DatasetNamespace, false, Scope) || !Scope.Equals(DatasetNamespace, ESearchCase::CaseSensitive) || !ValidSelector(Selector))
 { return EDnd5eRuleDefinitionMatchStatus::InvalidInput; }
 Candidates = QueryIds(DatasetNamespace, Selector.Category, Selector.bHasSource ? Selector.SourceId : FString{}, Selector.Name);
 if (!Selector.bHasSource) { return EDnd5eRuleDefinitionMatchStatus::MissingSource; }
 return Candidates.Num() == 1 ? EDnd5eRuleDefinitionMatchStatus::Matched : Candidates.IsEmpty() ? EDnd5eRuleDefinitionMatchStatus::NoMatch : EDnd5eRuleDefinitionMatchStatus::Ambiguous;
}

EDnd5eRuleDefinitionMatchStatus FDnd5eRuleDefinitionCatalog::ResolveReference(const FString& DatasetNamespace,
 const FDnd5eReferenceContent& Reference, FDnd5eRuleDefinition& Out, TArray<FDnd5eRecordId>& Candidates) const
{
 Out = {}; Candidates.Reset();
 if (Reference.bHasTargetRecordId)
 {
  const auto& Id = Reference.TargetRecordId;
  if (!Dnd5e::Rules::IsDefinitionCategory(Id.Category)) { return EDnd5eRuleDefinitionMatchStatus::UnsupportedCategory; }
  if (!Id.DatasetNamespace.Equals(DatasetNamespace, ESearchCase::CaseSensitive) || Id.SourceKey.IsEmpty()) { return EDnd5eRuleDefinitionMatchStatus::InvalidInput; }
  if (Reference.bHasTargetSelector)
  {
   FDnd5eRecordId Expected;
   if (!Reference.TargetSelector.bHasSource || !ValidSelector(Reference.TargetSelector) ||
    !Dnd5e::Rules::TryMakeId(DatasetNamespace, Reference.TargetSelector.Category, Reference.TargetSelector.Name, Reference.TargetSelector.SourceId, Expected) || Expected != Id)
   { return EDnd5eRuleDefinitionMatchStatus::InvalidInput; }
  }
  if (!TryGetDefinition(Id, Out)) { return EDnd5eRuleDefinitionMatchStatus::NoMatch; }
  Candidates.Add(Id); return EDnd5eRuleDefinitionMatchStatus::Matched;
 }
 if (!Reference.bHasTargetSelector) { return EDnd5eRuleDefinitionMatchStatus::InvalidInput; }
 const auto Status = MatchSelector(DatasetNamespace, Reference.TargetSelector, Candidates);
 if (Status == EDnd5eRuleDefinitionMatchStatus::Matched) { TryGetDefinition(Candidates[0], Out); }
 return Status;
}

TArray<FDnd5eRecordId> FDnd5eRuleDefinitionCatalog::FindPriorPrintings(const FDnd5eRecordId& Id) const
{ return PriorPrintings.FindRef(Id); }
