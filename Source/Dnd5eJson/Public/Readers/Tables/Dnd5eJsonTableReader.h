// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Tables/Dnd5eTableRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonTableReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonTableReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Table") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Table") TArray<FDnd5eTableRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Table") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonTableReader
{
public:
 static FDnd5eJsonTableReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
