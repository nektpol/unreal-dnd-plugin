// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Rewards/Dnd5eReward.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonRewardReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonRewardReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Reward") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Reward") TArray<FDnd5eReward> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Reward") TArray<FDnd5eDiagnostic> Diagnostics;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Reward") int32 SupplementsAttached = 0;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Reward") int32 UnmatchedSupplements = 0;
};
class DND5EJSON_API FDnd5eJsonRewardReader
{
public:
 static FDnd5eJsonRewardReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
