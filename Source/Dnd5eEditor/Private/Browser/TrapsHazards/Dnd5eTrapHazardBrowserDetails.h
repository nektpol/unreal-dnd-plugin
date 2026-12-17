// Developed by Neko Creative Technologies
#pragma once
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
class SVerticalBox;
namespace Dnd5eTrapHazardBrowserDetails
{
 FString KindLabel(const FDnd5eTrapHazardRecord& R);
 void StatBlock(SVerticalBox& Box,const FDnd5eTrapHazardRecord& R);
 void Images(SVerticalBox& Box,const FDnd5eTrapHazardRecord& R,const FString& Root);
}
