#pragma once
#include "Options/Dnd5eCharacterOption.h"
namespace Dnd5eOptionBrowserDetails
{
 FString KindLabel(const FDnd5eCharacterOption& Record);
 FText Summary(const FDnd5eCharacterOption& Record);
 FText Prerequisites(const FDnd5eCharacterOption& Record);
 FText Prerequisites(const TArray<FDnd5eOptionPrerequisite>& Alternatives);
 FString AbilityScores(const TArray<FDnd5eAbilityIncreaseOption>& Increases);
 FText Declarations(const TArray<FDnd5eAbilityIncreaseOption>& Increases,const TArray<FDnd5eOptionGrant>& GrantsList,const TArray<FDnd5eOptionSense>& Senses);
 FText Grants(const FDnd5eCharacterOption& Record);
}
