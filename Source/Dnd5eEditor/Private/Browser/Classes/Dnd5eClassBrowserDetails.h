// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Classes/Dnd5eClassRecord.h"
namespace Dnd5eClassBrowserDetails
{
 FString Ability(FGameplayTag Tag);
 FText Overview(const FDnd5eClassRecord& R);
 FText Training(const FDnd5eClassRecord& R);
 FText Equipment(const FDnd5eStartingEquipment& E);
 FText SpellGrants(const TArray<FDnd5eSpellGrantSet>& Grants);
 FText Equipment(const FDnd5eClassRecord& R);
 FText SpellGrants(const FDnd5eClassRecord& R);
 FText ProgressionChoices(const FDnd5eClassRecord& R);
 FText Citations(const FDnd5eClassRecord& R);
 bool HasGrants(const FDnd5eClassRecord& R);
 FString ProgressionName(const FString& Field);
}
