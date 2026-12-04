#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Classes/Dnd5eClassCatalog.h"
#include "Dnd5eClassCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eClassCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Class") bool ReplaceRecords(const TArray<FDnd5eClassRecord>& Records, TArray<FDnd5eDiagnostic>& Diagnostics);
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Class") bool TryGetRecord(const FDnd5eRecordId& Id, FDnd5eClassRecord& Out) const;
 UFUNCTION(BlueprintPure, Category="Dnd5e|Class") int32 GetRecordCount() const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Class") TArray<FDnd5eRecordId> QueryIds(const FString& DatasetNamespace, FGameplayTag Category) const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Class") EDnd5eClassMatchStatus MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="Dnd5e|Class") EDnd5eClassMatchStatus ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference, bool bApplyFeatureUidDefaults, FDnd5eClassRecord& Out, TArray<FDnd5eRecordId>& Candidates) const;
private:
 FDnd5eClassCatalog Catalog;
};
