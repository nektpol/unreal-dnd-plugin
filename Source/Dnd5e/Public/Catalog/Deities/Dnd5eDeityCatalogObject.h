// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Deities/Dnd5eDeityCatalog.h"
#include "Dnd5eDeityCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eDeityCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") bool ReplaceRecords(const TArray<FDnd5eDeityRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeityRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") TArray<FDnd5eRecordId> FindRelatedPrintings(const FDnd5eRecordId& DeityId) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eDeityRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") int32 GetRecordCount() const;
private:
 FDnd5eDeityCatalog Catalog;
};
