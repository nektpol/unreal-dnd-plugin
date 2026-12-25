// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Deities/Dnd5eDeityRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonDeityReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonDeityReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Deities") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Deities") TArray<FDnd5eDeityRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Deities") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonDeityReader
{
public:
 static FDnd5eJsonDeityReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
