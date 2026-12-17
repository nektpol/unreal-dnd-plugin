// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Objects/Dnd5eObjectRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonObjectReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonObjectReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Object") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Object") TArray<FDnd5eObjectRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Object") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Object") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Object") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonObjectReader
{
public:
 static FDnd5eJsonObjectReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
