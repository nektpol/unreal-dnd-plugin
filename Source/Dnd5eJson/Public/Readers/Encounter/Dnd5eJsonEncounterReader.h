// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Encounter/Dnd5eEncounterRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonEncounterReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonEncounterReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Encounter") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Encounter") TArray<FDnd5eEncounterRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Encounter") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonEncounterReader
{
public:
 static FDnd5eJsonEncounterReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
