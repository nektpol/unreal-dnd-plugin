// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Objects/Dnd5eObjectCatalog.h"
#include "Dnd5eObjectCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eObjectCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") bool ReplaceRecords(const TArray<FDnd5eObjectRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eObjectRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eObjectKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eObjectRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") int32 GetRecordCount() const;
private:
 FDnd5eObjectCatalog Catalog;
};
