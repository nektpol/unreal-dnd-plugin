// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Decks/Dnd5eDeckCatalog.h"
#include "Dnd5eDeckCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eDeckCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") bool ReplaceRecords(const TArray<FDnd5eDeckRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeckRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eDeckKind Kind) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") TArray<FDnd5eRecordId> FindContainingDecks(const FDnd5eRecordId& CardId) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eDeckRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") int32 GetRecordCount() const;
private:
 FDnd5eDeckCatalog Catalog;
};
