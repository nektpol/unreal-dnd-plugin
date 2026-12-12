// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Dnd5eOptionCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eOptionCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") bool ReplaceRecords(const TArray<FDnd5eCharacterOption>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCharacterOption& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,FGameplayTag Category) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") TArray<FDnd5eRecordId> QueryProgression(const FString& Namespace,const FDnd5eGrantProgression& Progression) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eCharacterOption& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") int32 GetRecordCount() const;
private:
 FDnd5eOptionCatalog Catalog;
};
