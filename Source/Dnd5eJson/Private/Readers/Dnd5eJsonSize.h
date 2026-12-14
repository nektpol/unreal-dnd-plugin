// Developed by Neko Creative Technologies
#pragma once
#include "Values/Dnd5eSize.h"

namespace Dnd5eJsonReader
{
 inline EDnd5eSize SizeFromCode(const FString& Code)
 {
  static const TMap<FString,EDnd5eSize> CodesBySize={{TEXT("T"),EDnd5eSize::Tiny},{TEXT("S"),EDnd5eSize::Small},{TEXT("M"),EDnd5eSize::Medium},{TEXT("L"),EDnd5eSize::Large},{TEXT("H"),EDnd5eSize::Huge},{TEXT("G"),EDnd5eSize::Gargantuan}};
  return CodesBySize.FindRef(Code);
 }
}
