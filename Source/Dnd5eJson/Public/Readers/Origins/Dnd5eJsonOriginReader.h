#pragma once
#include "CoreMinimal.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonOriginReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonOriginReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") TArray<FDnd5eOriginRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") int32 VersionsGenerated = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") int32 CopiesResolved = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Origin") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonOriginReader
{
public:
 static FDnd5eJsonOriginReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
