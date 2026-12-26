// Developed by Neko Creative Technologies

#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"

struct FDnd5eItem;

namespace Dnd5eJsonReader
{
	bool ReadItemSourceDetails(const FJsonObject& Object, const FString& Pointer,
		FDnd5eItem& Item, TSet<FString>& Consumed, FReadState& State);
}
