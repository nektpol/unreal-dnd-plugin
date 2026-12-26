// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Recipes/Dnd5eRecipeRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonRecipeReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonRecipeReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Recipe") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Recipe") TArray<FDnd5eRecipeRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Recipe") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Recipe") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Recipe") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonRecipeReader
{
public:
 static FDnd5eJsonRecipeReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
