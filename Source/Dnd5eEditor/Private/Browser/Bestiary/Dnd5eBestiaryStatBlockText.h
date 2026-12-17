// Developed by Neko Creative Technologies

#pragma once

#include "CoreMinimal.h"

struct FDnd5eCreature;
struct FDnd5eCreatureDefenseList;

namespace Dnd5eBestiaryStatBlockText
{
	struct FAbility
	{
		FText Label;
		FText Value;
	};

	struct FSection
	{
		FText Heading;
		FText Body;
		FText BodyMarkup;
	};

	struct FStatBlock
	{
		FText SourceMetadata;
		FText Classification;
		FText Vitals;
		FText VitalsMarkup;
		TArray<FAbility> Abilities;
		FText Facts;
		FText FactsMarkup;
		FText ChallengeMarkup;
		FText ProficiencyMarkup;
		TArray<FSection> Sections;
		FText Environment;
		FText EnvironmentMarkup;
		FText References;
		FText ReferencesMarkup;
	};

	FString FormatDefenses(const FDnd5eCreatureDefenseList& List);
	FStatBlock Build(const FDnd5eCreature& Creature);
	FText Format(const FDnd5eCreature& Creature);
}