// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Psionics/Dnd5ePsionic.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonPsionicReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonPsionicReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Psionic") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Psionic") TArray<FDnd5ePsionic> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Psionic") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonPsionicReader
{
public:
 static FDnd5eJsonPsionicReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
