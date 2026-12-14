// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Rewards/Dnd5eReward.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eRewardLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eRewardLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward")
 static bool CollectRewardReferences(const FDnd5eReward& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
