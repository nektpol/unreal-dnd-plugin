#pragma once
#include "CoreMinimal.h"
#include "Classes/Dnd5eClassRecord.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eClassCatalog.generated.h"
UENUM(BlueprintType)
enum class EDnd5eClassMatchStatus : uint8 { NotAttempted, Matched, MissingSource, Ambiguous, NoMatch, InvalidInput, UnsupportedCategory };
class DND5E_API FDnd5eClassCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eClassRecord>& Records, TArray<FDnd5eDiagnostic>& Diagnostics);
 bool TryGetRecord(const FDnd5eRecordId& Id, FDnd5eClassRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& DatasetNamespace, FGameplayTag Category) const;
 EDnd5eClassMatchStatus MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eClassMatchStatus ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference, bool bApplyFeatureUidDefaults, FDnd5eClassRecord& Out, TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eClassRecord> Records;
 TMap<FDnd5eRecordId, int32> Indices;
};
