// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Grants/Dnd5eGrantTypes.h"
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Grants/Dnd5eSpellGrant.h"

namespace Dnd5eJsonReader
{
 bool ReadPrimaryAbilities(const TSharedPtr<FJsonValue>& Value, const FString& At, TArray<FDnd5eAbilityGroup>& Out, FReadState& State);
 bool ReadAbilityRequirements(const TSharedPtr<FJsonValue>& Value, const FString& At, FDnd5eAbilityRequirements& Out, FReadState& State);
 bool ReadProficiencyGrants(const TSharedPtr<FJsonValue>& Value, const FString& At, TArray<FDnd5eProficiencyGrant>& Out, FReadState& State);
 bool ReadGrantProgressions(const TSharedPtr<FJsonValue>& Value, const FString& At, FGameplayTag Category, TArray<FDnd5eGrantProgression>& Out, FReadState& State);
 bool ReadMasteryProgression(const TSharedPtr<FJsonValue>& Value, const FString& At, TArray<FDnd5eGrantProgression>& Out, FReadState& State);
 bool ReadEquipmentChoices(const TSharedPtr<FJsonValue>& Data,const FString& P,FDnd5eStartingEquipment& Out,FReadState& S);
 bool ReadStartingEquipment(const TSharedPtr<FJsonValue>& Value, const FString& At, FDnd5eStartingEquipment& Out, FReadState& State);
 bool ReadAdditionalSpells(const TSharedPtr<FJsonValue>& Value, const FString& At, TArray<FDnd5eSpellGrantSet>& Out, FReadState& State);
 bool ReadFixedSpellProgression(const TSharedPtr<FJsonValue>& Value, const FString& At, TArray<FDnd5eFixedSpellProgression>& Out, FReadState& State);
}
