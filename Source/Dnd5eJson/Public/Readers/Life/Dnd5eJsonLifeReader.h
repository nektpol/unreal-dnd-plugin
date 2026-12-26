// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Life/Dnd5eLifeRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonLifeReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonLifeReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Life") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Life") TArray<FDnd5eLifeRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Life") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonLifeReader
{
public:
 static FDnd5eJsonLifeReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
