// Developed by Neko Creative Technologies

#pragma once

#include "Readers/Bestiary/Dnd5eJsonCreatureCopyResolver.h"

namespace Dnd5eJsonCreatureVersionReader
{
	bool Expand(const FDnd5eCreatureCopyRow& Parent, const FDnd5eCreatureCopyIndex& Index,
		TArray<FDnd5eCreatureCopyRow>& Out, Dnd5eJsonReader::FReadState& State);
}
