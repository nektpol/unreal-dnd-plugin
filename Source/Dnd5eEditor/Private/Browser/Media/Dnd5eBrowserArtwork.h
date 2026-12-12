// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Content/Dnd5eContentType.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
class SWidget;
namespace Dnd5eBrowserArtwork
{
 struct FArtwork { TStrongObjectPtr<UTexture2D> Texture;FSlateBrush Brush; };
 UTexture2D* LoadTexture(const FString& Path);
 TSharedPtr<FArtwork> LoadLocal(const FDnd5eMediaReference& Resource,const FString& Root,float MaximumSize);
 TSharedRef<SWidget> MakeGallery(const TArray<FDnd5eContentBlock>& Images,const FString& Root);
}
