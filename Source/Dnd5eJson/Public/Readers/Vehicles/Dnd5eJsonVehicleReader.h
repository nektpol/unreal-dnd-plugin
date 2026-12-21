// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Vehicles/Dnd5eVehicleRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonVehicleReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonVehicleReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Vehicles") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Vehicles") TArray<FDnd5eVehicleRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Vehicles") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Vehicles") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Vehicles") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonVehicleReader
{
public:
 static FDnd5eJsonVehicleReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
