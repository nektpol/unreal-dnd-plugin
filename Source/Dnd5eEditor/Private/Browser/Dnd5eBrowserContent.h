// Developed by Neko Creative Technologies
#pragma once
#include "Content/Dnd5eContentType.h"

class SVerticalBox;
namespace Dnd5eBrowserContent
{
 inline const FLinearColor Gold(0.82f,0.52f,0.16f),Blue(0.30f,0.63f,0.92f);
 void Text(SVerticalBox& Box,const FText& Value);
 void Fact(SVerticalBox& Box,const TCHAR* Label,const FString& Value,bool bRich=false);
 void Heading(SVerticalBox& Box,const FString& Title);
 void Content(SVerticalBox& Box,const TArray<FDnd5eContentBlock>& Blocks,int32 Depth=0);
}
