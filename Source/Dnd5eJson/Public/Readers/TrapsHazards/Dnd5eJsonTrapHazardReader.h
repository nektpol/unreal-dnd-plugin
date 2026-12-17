// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonTrapHazardReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonTrapHazardReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Traps and Hazards") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eTrapHazardRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Traps and Hazards") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Traps and Hazards") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonTrapHazardReader
{
public:
 static FDnd5eJsonTrapHazardReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
