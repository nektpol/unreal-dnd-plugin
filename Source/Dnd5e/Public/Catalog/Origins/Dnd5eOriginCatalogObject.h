// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Origins/Dnd5eOriginCatalog.h"
#include "Dnd5eOriginCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eOriginCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") bool ReplaceRecords(const TArray<FDnd5eOriginRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eOriginRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,FGameplayTag Category) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eOriginRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") int32 GetRecordCount() const;
private:
 FDnd5eOriginCatalog Catalog;
};
