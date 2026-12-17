// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/TrapsHazards/Dnd5eTrapHazardCatalog.h"
#include "Dnd5eTrapHazardCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eTrapHazardCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") bool ReplaceRecords(const TArray<FDnd5eTrapHazardRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eTrapHazardRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eTrapHazardKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eTrapHazardRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") int32 GetRecordCount() const;
private:
 FDnd5eTrapHazardCatalog Catalog;
};
