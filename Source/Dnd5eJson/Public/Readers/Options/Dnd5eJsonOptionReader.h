#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonOptionReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonOptionReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") TArray<FDnd5eCharacterOption> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") int32 VersionsGenerated = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") int32 CopiesResolved = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonOptionReader
{
public:
 static FDnd5eJsonOptionReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
