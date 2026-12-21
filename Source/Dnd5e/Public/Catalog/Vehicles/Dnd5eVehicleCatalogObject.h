// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Vehicles/Dnd5eVehicleCatalog.h"
#include "Dnd5eVehicleCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eVehicleCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") bool ReplaceRecords(const TArray<FDnd5eVehicleRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVehicleRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eVehicleKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eVehicleRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") int32 GetRecordCount() const;
private:
 FDnd5eVehicleCatalog Catalog;
};
