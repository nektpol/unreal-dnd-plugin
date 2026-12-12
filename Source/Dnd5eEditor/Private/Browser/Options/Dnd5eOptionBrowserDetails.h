#pragma once
#include "Options/Dnd5eCharacterOption.h"
namespace Dnd5eOptionBrowserDetails
{
 FText Summary(const FDnd5eCharacterOption& Record);
 FText Prerequisites(const FDnd5eCharacterOption& Record);
 FText Grants(const FDnd5eCharacterOption& Record);
}
