// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Loot/Dnd5eLootRecord.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
class DND5E_API FDnd5eLootCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eLootRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLootRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eLootKind Kind) const;
 bool FindByType(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,const FString& Type,FDnd5eLootRecord& Out) const;
 bool FindByChallenge(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,int32 Challenge,FDnd5eLootRecord& Out) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eLootRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eLootRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
};
