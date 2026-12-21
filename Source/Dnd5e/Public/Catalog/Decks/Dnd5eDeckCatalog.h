// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Decks/Dnd5eDeckRecord.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
class DND5E_API FDnd5eDeckCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eDeckRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeckRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,EDnd5eDeckKind Kind) const;
 TArray<FDnd5eRecordId> FindContainingDecks(const FDnd5eRecordId& CardId) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eDeckRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eDeckRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
 TMap<FDnd5eRecordId,TArray<FDnd5eRecordId>> ContainingDecks;
};
