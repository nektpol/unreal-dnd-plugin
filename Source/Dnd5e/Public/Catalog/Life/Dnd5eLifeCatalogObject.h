// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Life/Dnd5eLifeCatalog.h"
#include "Dnd5eLifeCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eLifeCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") bool ReplaceRecords(const TArray<FDnd5eLifeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLifeRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eLifeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") int32 GetRecordCount() const;
private:
 FDnd5eLifeCatalog Catalog;
};
