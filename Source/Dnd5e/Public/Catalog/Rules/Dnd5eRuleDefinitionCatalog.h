#pragma once
#include "CoreMinimal.h"
#include "Rules/Dnd5eRuleDefinition.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eRuleDefinitionCatalog.generated.h"

UENUM(BlueprintType)
enum class EDnd5eRuleDefinitionMatchStatus : uint8
{
 NotAttempted, Matched, MissingSource, Ambiguous, NoMatch, InvalidInput, UnsupportedCategory
};

// Read operations return independent copies. The caller owns synchronization.
class DND5E_API FDnd5eRuleDefinitionCatalog
{
public:
 bool ReplaceDefinitions(const TArray<FDnd5eRuleDefinition>& Definitions, TArray<FDnd5eDiagnostic>& Diagnostics);
 bool TryGetDefinition(const FDnd5eRecordId& Id, FDnd5eRuleDefinition& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& DatasetNamespace, FGameplayTag Category, const FString& SourceId, const FString& Name) const;
 int32 GetDefinitionCount() const { return Records.Num(); }
 EDnd5eRuleDefinitionMatchStatus MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector,
  TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eRuleDefinitionMatchStatus ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference,
  FDnd5eRuleDefinition& Out, TArray<FDnd5eRecordId>& Candidates) const;
 TArray<FDnd5eRecordId> FindPriorPrintings(const FDnd5eRecordId& Id) const;
private:
 TArray<FDnd5eRuleDefinition> Records;
 TMap<FDnd5eRecordId, int32> Indices;
 TMap<FDnd5eRecordId, TArray<FDnd5eRecordId>> PriorPrintings;
};
