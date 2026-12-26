// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Recipes/Dnd5eRecipeRecord.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
class DND5E_API FDnd5eRecipeCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eRecipeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eRecipeRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eRecipeDiet Diet) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eRecipeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eRecipeRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
};
