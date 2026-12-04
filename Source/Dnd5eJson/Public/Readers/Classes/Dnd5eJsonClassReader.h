#pragma once
#include "CoreMinimal.h"
#include "Classes/Dnd5eClassRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonClassReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonClassReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Class") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Class") TArray<FDnd5eClassRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Class") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Class") int32 CopiesResolved = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Class") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Class") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonClassReader
{
public:
 static FDnd5eJsonClassReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
