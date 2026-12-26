#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Rules/Dnd5eRuleDefinition.h"
#include "Rules/Dnd5eVariantRuleDetails.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eRuleDefinitionLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eRuleDefinitionLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules")
 static bool TryGetVariantRuleDetails(const FDnd5eRuleDefinition& Definition, FDnd5eVariantRuleDetails& Out);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Rules")
 static bool CollectVariantRuleReferences(const FDnd5eRuleDefinition& Definition, TArray<FDnd5eContentReferenceOccurrence>& Occurrences, TArray<FDnd5eDiagnostic>& Diagnostics);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules")
 static bool TryGetActionDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eActionDefinitionDetails& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules")
 static bool TryGetSkillDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eSkillDefinitionDetails& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules")
 static bool TryGetDiseaseDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eDiseaseDefinitionDetails& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules")
 static bool TryGetLanguageDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eLanguageDefinitionDetails& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules")
 static bool TryGetLanguageScriptDefinitionDetails(const FDnd5eRuleDefinition& Definition, FDnd5eLanguageScriptDefinitionDetails& Out);
};
