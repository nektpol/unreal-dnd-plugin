// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Deities/Dnd5eDeityRecord.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
class DND5E_API FDnd5eDeityCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eDeityRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeityRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace) const;
 TArray<FDnd5eRecordId> FindRelatedPrintings(const FDnd5eRecordId& DeityId) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eDeityRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eDeityRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
 TMultiMap<FString,int32> PrintNames;
};
