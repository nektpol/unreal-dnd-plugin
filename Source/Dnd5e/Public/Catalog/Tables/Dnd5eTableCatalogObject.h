// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Tables/Dnd5eTableCatalog.h"
#include "Dnd5eTableCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eTableCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") bool ReplaceRecords(const TArray<FDnd5eTableRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eTableRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eTableKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eTableRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") int32 GetRecordCount() const;
private:
 FDnd5eTableCatalog Catalog;
};
