// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "CultsBoons/Dnd5eCultBoonRecord.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
class DND5E_API FDnd5eCultBoonCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eCultBoonRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCultBoonRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eCultBoonKind Kind) const;
 TArray<FDnd5eRecordId> FindPriorPrintings(const FDnd5eRecordId& Id) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eCultBoonRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eCultBoonRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
 TMap<FDnd5eRecordId,TArray<FDnd5eRecordId>> PriorPrintings;
};
