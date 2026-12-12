// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eOptionCatalog.generated.h"
UENUM(BlueprintType)
enum class EDnd5eOptionMatchStatus : uint8 { NotAttempted, Matched, MissingSource, Ambiguous, NoMatch, InvalidInput, UnsupportedCategory };
class DND5E_API FDnd5eOptionCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eCharacterOption>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCharacterOption& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,FGameplayTag Category) const;
 TArray<FDnd5eRecordId> QueryProgression(const FString& Namespace,const FDnd5eGrantProgression& Progression) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eCharacterOption& Out,TArray<FDnd5eRecordId>& Candidates) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TArray<FDnd5eCharacterOption> Records;
 TMap<FDnd5eRecordId,int32> Indices;
};
