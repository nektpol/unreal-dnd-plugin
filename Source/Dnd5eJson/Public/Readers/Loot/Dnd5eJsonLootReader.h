// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Loot/Dnd5eLootRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonLootReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonLootReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Loot") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Loot") TArray<FDnd5eLootRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Loot") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonLootReader
{
public:
 static FDnd5eJsonLootReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
