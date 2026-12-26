#include "Rules/Dnd5eRuleDefinition.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Rules/Dnd5eVariantRuleDetails.h"
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
#include "Dnd5eTags.h"

bool Dnd5e::Rules::IsDefinitionCategory(FGameplayTag Category)
{
 return Category == Dnd5e::Category::Rule || Category == Dnd5e::Category::Condition || Category == Dnd5e::Category::Disease ||
  Category == Dnd5e::Category::Status || Category == Dnd5e::Category::Action || Category == Dnd5e::Category::Skill ||
  Category == Dnd5e::Category::Sense || Category == Dnd5e::Category::Language || Category == Dnd5e::Category::LanguageScript;
}

bool Dnd5e::Rules::TryMakeId(const FString& DatasetNamespace, FGameplayTag Category, const FString& Name, const FString& SourceId, FDnd5eRecordId& Out)
{
 using namespace Dnd5e::IdentityInternal;
 Out = {};
 FString Scope, Key, Source;
 if (!IsDefinitionCategory(Category) || !NormalizeIdPart(DatasetNamespace, false, Scope) ||
  !NormalizeIdPart(Name, true, Key) || !NormalizeIdPart(SourceId, true, Source)) { return false; }
 Out.DatasetNamespace = MoveTemp(Scope); Out.Category = Category;
 Out.SourceKey = TEXT("dnd5e:rule:v1:") + EscapeIdPart(Key) + TEXT("|") + EscapeIdPart(Source);
 return true;
}

bool Dnd5e::Rules::TryMakeReprintId(const FString& DatasetNamespace, const FDnd5eRecordSelector& Target, FDnd5eRecordId& Out)
{
 Out = {};
 if (!Target.bHasSource || Target.Qualifier.IsValid()) { return false; }
 if (Target.Category == Dnd5e::Category::Hazard || Target.Category == Dnd5e::Category::Trap)
 { return Dnd5e::TrapsHazards::TryMakeId(DatasetNamespace, Target, Out); }
 return TryMakeId(DatasetNamespace, Target.Category, Target.Name, Target.SourceId, Out);
}

bool Dnd5e::Rules::HasValidDetails(const FDnd5eRuleDefinition& Definition)
{
 const auto Category = Definition.Header.RecordId.Category;
 const UScriptStruct* Expected = nullptr;
 if (Category == Dnd5e::Category::Rule) { Expected = FDnd5eVariantRuleDetails::StaticStruct(); }
 else if (Category == Dnd5e::Category::Action) { Expected = FDnd5eActionDefinitionDetails::StaticStruct(); }
 else if (Category == Dnd5e::Category::Skill) { Expected = FDnd5eSkillDefinitionDetails::StaticStruct(); }
 else if (Category == Dnd5e::Category::Disease) { Expected = FDnd5eDiseaseDefinitionDetails::StaticStruct(); }
 else if (Category == Dnd5e::Category::Language) { Expected = FDnd5eLanguageDefinitionDetails::StaticStruct(); }
 else if (Category == Dnd5e::Category::LanguageScript) { Expected = FDnd5eLanguageScriptDefinitionDetails::StaticStruct(); }
 return IsDefinitionCategory(Category) && Definition.Details.GetScriptStruct() == Expected;
}
