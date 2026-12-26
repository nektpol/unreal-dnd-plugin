// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Homecrafts/Dnd5eHomecraftRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonHomecraftReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonHomecraftReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Homecraft") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Homecraft") TArray<FDnd5eHomecraftRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Homecraft") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Homecraft") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Homecraft") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonHomecraftReader
{
public:
 static FDnd5eJsonHomecraftReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
