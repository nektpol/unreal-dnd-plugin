// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Loot/Dnd5eLootCatalog.h"
#include "Dnd5eLootCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eLootCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") bool ReplaceRecords(const TArray<FDnd5eLootRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLootRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eLootKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") bool FindByType(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,const FString& Type,FDnd5eLootRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") bool FindByChallenge(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,int32 Challenge,FDnd5eLootRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eLootRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") int32 GetRecordCount() const;
private:
 FDnd5eLootCatalog Catalog;
};
