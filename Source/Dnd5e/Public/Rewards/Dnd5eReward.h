// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Dnd5eReward.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eReward
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") FString RewardType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") FString Rarity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") TArray<FDnd5eSpellGrantSet> AdditionalSpells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") TArray<FDnd5eRecordSelector> Facilities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Reward") FString SourceRecordJson;
};

namespace Dnd5e::Rewards
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
