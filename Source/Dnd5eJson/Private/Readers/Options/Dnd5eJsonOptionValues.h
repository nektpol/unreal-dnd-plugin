#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Options/Dnd5eCharacterOption.h"
struct FDnd5eOriginRecord;
namespace Dnd5eJsonReader
{
 bool ReadRequirementsAndHints(const FJsonObject& O,const FString& At,TArray<FDnd5eOptionPrerequisite>& Prerequisites,
  EDnd5eDataAvailability& TextHint,EDnd5eDataAvailability& ImageHint,FReadState& S);
 bool ReadOriginDeclarations(const FJsonObject& O,const FString& At,FDnd5eOriginRecord& Out,FReadState& S);
 bool ReadOptionValues(const FJsonObject& Object,const FString& At,FDnd5eCharacterOption& Out,FReadState& State);
}
