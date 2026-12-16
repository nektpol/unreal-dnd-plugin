// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Psionics/Dnd5ePsionicCatalog.h"
#include "Dnd5ePsionicCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5ePsionicCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") bool ReplaceRecords(const TArray<FDnd5ePsionic>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5ePsionic& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5ePsionicKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5ePsionic& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") int32 GetRecordCount() const;
private:
 FDnd5ePsionicCatalog Catalog;
};
