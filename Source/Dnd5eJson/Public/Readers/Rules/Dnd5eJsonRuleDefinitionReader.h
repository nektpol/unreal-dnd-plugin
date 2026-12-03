#pragma once
#include "CoreMinimal.h"
#include "Rules/Dnd5eRuleDefinition.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonRuleDefinitionReader.generated.h"

USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonRuleDefinitionReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Rules") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Rules") TArray<FDnd5eRuleDefinition> Definitions;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Rules") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Rules") int32 AttachedSupplements = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Rules") int32 UnmatchedSupplements = 0;
};

class DND5EJSON_API FDnd5eJsonRuleDefinitionReader
{
public:
 static FDnd5eJsonRuleDefinitionReadResult Read(const FDnd5eJsonDocument& Document);
 static FDnd5eJsonRuleDefinitionReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
