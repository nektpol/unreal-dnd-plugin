// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
class DND5E_API FDnd5eOriginCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eOriginRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eOriginRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,FGameplayTag Category) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eOriginRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eOriginRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
};
