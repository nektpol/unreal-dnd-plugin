// Developed by Neko Creative Technologies
#pragma once
#include "Content/Dnd5eContentType.h"
#include "Browser/Dnd5eBrowserText.h"

class SVerticalBox;
class ITextDecorator;
namespace Dnd5eBrowserContent
{
 inline const FLinearColor Gold(0.82f,0.52f,0.16f),Blue(0.30f,0.63f,0.92f);
 void Text(SVerticalBox& Box,const FText& Value);
 void Fact(SVerticalBox& Box,const TCHAR* Label,const FString& Value,bool bRich=false);
 void Heading(SVerticalBox& Box,const FString& Title);
 struct FLinks
 {
  const Dnd5eBrowserText::FReferenceLink& Resolve;
  const TArray<TSharedRef<ITextDecorator>>& Decorators;
 };
 void Content(SVerticalBox& Box,const TArray<FDnd5eContentBlock>& Blocks,int32 Depth=0,const FLinks* Links=nullptr);
}
