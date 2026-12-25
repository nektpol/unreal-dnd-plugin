// Developed by Neko Creative Technologies
#pragma once
#include "Content/Dnd5eContentType.h"

namespace Dnd5ePublicationArtwork
{
 inline void Illustrations(const TArray<FDnd5eContentBlock>& Blocks,TArray<FDnd5eContentBlock>& Out,int32 Depth=0)
 {
  if (Depth>24) { return; }
  for (const auto& Block:Blocks)
  {
   if (Block.Payload.GetPtr<FDnd5eImageContent>()) { Out.Add(Block); }
   else if (const auto* Section=Block.Payload.GetPtr<FDnd5eSectionContent>()) { Illustrations(Section->Blocks,Out,Depth+1); }
  }
 }
}
