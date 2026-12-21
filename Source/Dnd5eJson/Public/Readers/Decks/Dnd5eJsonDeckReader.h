// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Decks/Dnd5eDeckRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonDeckReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonDeckReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Decks") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Decks") TArray<FDnd5eDeckRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Decks") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonDeckReader
{
public:
 static FDnd5eJsonDeckReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
