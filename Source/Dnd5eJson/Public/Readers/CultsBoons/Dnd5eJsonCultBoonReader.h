// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "CultsBoons/Dnd5eCultBoonRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonCultBoonReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonCultBoonReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Cults and Boons") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Cults and Boons") TArray<FDnd5eCultBoonRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Cults and Boons") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonCultBoonReader
{
public:
 static FDnd5eJsonCultBoonReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
