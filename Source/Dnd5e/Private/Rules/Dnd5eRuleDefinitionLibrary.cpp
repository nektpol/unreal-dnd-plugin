#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Dnd5eTags.h"
#include "Grants/Dnd5eDeclarationReferences.h"

bool UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(const FDnd5eRuleDefinition& Definition, FDnd5eVariantRuleDetails& Out)
{
 Out = {};
 if (Definition.Header.RecordId.Category != Dnd5e::Category::Rule || !Dnd5e::Rules::HasValidDetails(Definition)) { return false; }
 Out = Definition.Details.Get<FDnd5eVariantRuleDetails>();
 return true;
}

bool UDnd5eRuleDefinitionLibrary::CollectVariantRuleReferences(const FDnd5eRuleDefinition& Definition,
 TArray<FDnd5eContentReferenceOccurrence>& Occurrences, TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset(); Diagnostics.Reset();
 const auto& Id = Definition.Header.RecordId;
 FDnd5eRecordId Expected;
 if (Id.Category != Dnd5e::Category::Rule || !Dnd5e::Rules::HasValidDetails(Definition) || Definition.Header.Provenance.IsEmpty() ||
  !Dnd5e::Rules::TryMakeId(Id.DatasetNamespace, Id.Category, Definition.Header.DisplayName, Definition.Header.Provenance[0].SourceId, Expected) || Expected != Id)
 { return CollectionFailure(Definition, TEXT("/Header/RecordId"), TEXT("Invalid variant rule definition."), Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Definition, Definition.Description, TEXT("/Description"), Out, Diagnostics)) { return false; }
 for (int32 I = 0; I < Definition.ReprintSelectors.Num(); ++I)
 {
  const auto& Target = Definition.ReprintSelectors[I];
  const FString Path = FString::Printf(TEXT("/ReprintSelectors/%d"), I);
  FDnd5eRecordId Key;
  if (!Dnd5e::Rules::TryMakeReprintId(Id.DatasetNamespace, Target, Key) || Key == Id)
  { return CollectionFailure(Definition, Path, TEXT("Invalid variant rule reprint."), Diagnostics); }
  const FString Source = Definition.Relationships.IsValidIndex(I) ? Definition.Relationships[I].SourceReference : FString{};
  if (!Selector(Definition, Target, Path, Source, Out, Diagnostics, &Key)) { return false; }
 }
 Occurrences = MoveTemp(Out); return true;
}

bool UDnd5eRuleDefinitionLibrary::TryGetActionDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eActionDefinitionDetails& Out)
{
 Out = {};
 const auto* Value = Definition.Details.GetPtr<FDnd5eActionDefinitionDetails>();
 if (Definition.Header.RecordId.Category != Dnd5e::Category::Action || Definition.Details.GetScriptStruct() != FDnd5eActionDefinitionDetails::StaticStruct() || !Value) { return false; }
 Out = *Value; return true;
}
bool UDnd5eRuleDefinitionLibrary::TryGetSkillDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eSkillDefinitionDetails& Out)
{
 Out = {};
 const auto* Value = Definition.Details.GetPtr<FDnd5eSkillDefinitionDetails>();
 if (Definition.Header.RecordId.Category != Dnd5e::Category::Skill || Definition.Details.GetScriptStruct() != FDnd5eSkillDefinitionDetails::StaticStruct() || !Value) { return false; }
 Out = *Value; return true;
}
bool UDnd5eRuleDefinitionLibrary::TryGetDiseaseDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eDiseaseDefinitionDetails& Out)
{
 Out = {};
 const auto* Value = Definition.Details.GetPtr<FDnd5eDiseaseDefinitionDetails>();
 if (Definition.Header.RecordId.Category != Dnd5e::Category::Disease || Definition.Details.GetScriptStruct() != FDnd5eDiseaseDefinitionDetails::StaticStruct() || !Value) { return false; }
 Out = *Value; return true;
}
bool UDnd5eRuleDefinitionLibrary::TryGetLanguageDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eLanguageDefinitionDetails& Out)
{
 Out = {};
 const auto* Value = Definition.Details.GetPtr<FDnd5eLanguageDefinitionDetails>();
 if (Definition.Header.RecordId.Category != Dnd5e::Category::Language || Definition.Details.GetScriptStruct() != FDnd5eLanguageDefinitionDetails::StaticStruct() || !Value) { return false; }
 Out = *Value; return true;
}
bool UDnd5eRuleDefinitionLibrary::TryGetLanguageScriptDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eLanguageScriptDefinitionDetails& Out)
{
 Out = {};
 const auto* Value = Definition.Details.GetPtr<FDnd5eLanguageScriptDefinitionDetails>();
 if (Definition.Header.RecordId.Category != Dnd5e::Category::LanguageScript || Definition.Details.GetScriptStruct() != FDnd5eLanguageScriptDefinitionDetails::StaticStruct() || !Value) { return false; }
 Out = *Value; return true;
}
