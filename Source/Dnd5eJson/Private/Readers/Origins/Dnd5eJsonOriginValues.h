#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Origins/Dnd5eOriginRecord.h"
namespace Dnd5eJsonReader
{
 bool ReadOriginValues(const FJsonObject& O,const FString& At,FDnd5eOriginRecord& Out,FReadState& S);
}
