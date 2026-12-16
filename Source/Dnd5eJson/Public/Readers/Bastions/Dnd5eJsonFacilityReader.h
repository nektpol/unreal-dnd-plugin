// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Bastions/Dnd5eFacility.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonFacilityReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonFacilityReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Facility") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Facility") TArray<FDnd5eFacility> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Facility") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Facility") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Facility") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonFacilityReader
{
public:
 static FDnd5eJsonFacilityReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
