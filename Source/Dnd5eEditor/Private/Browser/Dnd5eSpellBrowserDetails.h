// Developed by Neko Creative Technologies

#pragma once
#include "CoreMinimal.h"
#include "Content/Dnd5eContentType.h"
#include "Browser/Dnd5eBrowserText.h"

struct FDnd5eSpell;

struct FDnd5eSpellBrowserDetails
{
	FText Title;
	FText Source;
	FText Classification;
	FText Mechanics;
	FText Description;
	TArray<FDnd5eContentBlock> DescriptionBlocks;
	FString SourceId;
};

namespace Dnd5eSpellBrowserDetails
{
	FDnd5eSpellBrowserDetails Build(const FDnd5eSpell& Spell);
	FText FormatMechanics(const FDnd5eSpell& Spell, const Dnd5eBrowserText::FReferenceLink* Links = nullptr);
}