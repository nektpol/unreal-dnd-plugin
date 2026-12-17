// Developed by Neko Creative Technologies
#pragma once
#include "Objects/Dnd5eObjectRecord.h"
class SVerticalBox;
namespace Dnd5eObjectBrowserDetails
{
 FString KindLabel(const FDnd5eObjectRecord& R);
 void StatBlock(SVerticalBox& Box,const FDnd5eObjectRecord& R,const FString& Root);
 void Images(SVerticalBox& Box,const FDnd5eObjectRecord& R,const FString& Root);
}
