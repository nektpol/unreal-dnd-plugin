// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Bastions/Dnd5eFacilityCatalog.h"
#include "Dnd5eFacilityCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eFacilityCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") bool ReplaceRecords(const TArray<FDnd5eFacility>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eFacility& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eFacilityKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eFacility& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") int32 GetRecordCount() const;
private:
 FDnd5eFacilityCatalog Catalog;
};
