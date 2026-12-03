#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Dnd5eTags.h"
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
