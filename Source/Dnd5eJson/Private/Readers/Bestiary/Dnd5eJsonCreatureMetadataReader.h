// Developed by Neko Creative Technologies

#pragma once

#include "Readers/Dnd5eJsonReaderInternal.h"

struct FDnd5eCreature;

namespace Dnd5eJsonCreatureMetadataReader
{
	bool Read(const FJsonObject& Object, const FString& Pointer,
		FDnd5eCreature& Creature, Dnd5eJsonReader::FReadState& State);
}
