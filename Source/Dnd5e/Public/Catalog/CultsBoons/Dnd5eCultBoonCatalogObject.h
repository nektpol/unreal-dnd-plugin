// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/CultsBoons/Dnd5eCultBoonCatalog.h"
#include "Dnd5eCultBoonCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eCultBoonCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") bool ReplaceRecords(const TArray<FDnd5eCultBoonRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCultBoonRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eCultBoonKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") TArray<FDnd5eRecordId> FindPriorPrintings(const FDnd5eRecordId& Id) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eCultBoonRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") int32 GetRecordCount() const;
private:
 FDnd5eCultBoonCatalog Catalog;
};
