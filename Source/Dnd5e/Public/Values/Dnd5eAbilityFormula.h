// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Dnd5eAbilityFormula.generated.h"

// Unevaluated base + optional proficiency + one selected ability modifier.
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eAbilityFormula
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Formula") int32 Base = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Formula") bool bAddProficiencyBonus = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Formula") FGameplayTagContainer Abilities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Formula") bool bUseSpellcastingAbility = false;
};
