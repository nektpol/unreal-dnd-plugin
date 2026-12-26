#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Rules/Dnd5eRuleDefinitionCatalog.h"
#include "Dnd5eRuleDefinitionCatalogObject.generated.h"

UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eRuleDefinitionCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Rules") bool ReplaceDefinitions(const TArray<FDnd5eRuleDefinition>& Definitions, TArray<FDnd5eDiagnostic>& Diagnostics);
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Rules") bool TryGetDefinition(const FDnd5eRecordId& Id, FDnd5eRuleDefinition& Out) const;
 UFUNCTION(BlueprintPure, Category="Dnd5e|Rules") int32 GetDefinitionCount() const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Rules") TArray<FDnd5eRecordId> QueryIds(const FString& DatasetNamespace, FGameplayTag Category, const FString& SourceId, const FString& Name) const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Rules") EDnd5eRuleDefinitionMatchStatus MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Rules") EDnd5eRuleDefinitionMatchStatus ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference, FDnd5eRuleDefinition& Out, TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Rules")
 TArray<FDnd5eRecordId> FindPriorPrintings(const FDnd5eRecordId& Id) const;
private:
 FDnd5eRuleDefinitionCatalog Catalog;
};
