// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Recipes/Dnd5eRecipeCatalog.h"
#include "Dnd5eRecipeCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eRecipeCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") bool ReplaceRecords(const TArray<FDnd5eRecipeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eRecipeRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eRecipeDiet Diet) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eRecipeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") int32 GetRecordCount() const;
private:
 FDnd5eRecipeCatalog Catalog;
};
