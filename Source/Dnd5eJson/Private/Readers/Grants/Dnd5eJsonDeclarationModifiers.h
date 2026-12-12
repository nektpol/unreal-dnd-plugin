#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
namespace Dnd5eJsonReader
{
 bool ApplyDeclarationArrayOperation(FJsonObject& Target,const FString& Field,const TSharedPtr<FJsonValue>& Value,const FString& At,FReadState& S);
}
