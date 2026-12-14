#pragma once
#include "CoreMinimal.h"
#include "Rewards/Dnd5eReward.h"
#include "UObject/Object.h"
#include "Dnd5eRewardBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eRewardBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Reward") FDnd5eReward Record;
};
