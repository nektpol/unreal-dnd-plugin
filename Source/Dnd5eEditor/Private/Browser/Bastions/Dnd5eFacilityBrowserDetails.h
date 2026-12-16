// Developed by Neko Creative Technologies
#pragma once
#include "Bastions/Dnd5eFacility.h"

class SVerticalBox;
namespace Dnd5eFacilityBrowserDetails
{
 FString KindLabel(const FDnd5eFacility& Record);
 void Overview(SVerticalBox& Box,const FDnd5eFacility& Record);
}
