// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Homecrafts/Dnd5eHomecraftCatalog.h"
#include "Dnd5eHomecraftCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eHomecraftCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") bool ReplaceRecords(const TArray<FDnd5eHomecraftRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eHomecraftRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eHomecraftLevel Level) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eHomecraftRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") int32 GetRecordCount() const;
private:
 FDnd5eHomecraftCatalog Catalog;
};
