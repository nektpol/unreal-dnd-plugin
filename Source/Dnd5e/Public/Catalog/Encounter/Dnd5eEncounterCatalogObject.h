// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Encounter/Dnd5eEncounterCatalog.h"
#include "Dnd5eEncounterCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eEncounterCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") bool ReplaceRecords(const TArray<FDnd5eEncounterRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eEncounterRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eEncounterRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") int32 GetRecordCount() const;
private:
 FDnd5eEncounterCatalog Catalog;
};
