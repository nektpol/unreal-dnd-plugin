// Developed by Neko Creative Technologies
#pragma once
#include "Vehicles/Dnd5eVehicleRecord.h"
class SVerticalBox;
namespace Dnd5eVehicleBrowserDetails
{
 FString KindLabel(const FDnd5eVehicleRecord& R);
 void StatBlock(SVerticalBox& Box,const FDnd5eVehicleRecord& R,const FString& Root);
 void Images(SVerticalBox& Box,const FDnd5eVehicleRecord& R,const FString& Root);
}
