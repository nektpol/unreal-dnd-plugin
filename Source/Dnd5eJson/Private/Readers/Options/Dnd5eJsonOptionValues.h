#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Options/Dnd5eCharacterOption.h"
namespace Dnd5eJsonReader
{
 bool ReadOptionValues(const FJsonObject& Object,const FString& At,FDnd5eCharacterOption& Out,FReadState& State);
}
