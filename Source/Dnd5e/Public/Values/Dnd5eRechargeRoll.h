// Developed by Neko Creative Technologies

#pragma once

#include "CoreMinimal.h"
#include "Dnd5eRechargeRoll.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eRechargeRoll
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Roll")
	int32 DieSides = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Roll")
	int32 Minimum = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Roll")
	int32 Maximum = 6;
};
