// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Values/Dnd5eMediaReference.h"
#include "Content/Dnd5eContentType.h"
#include "Dnd5eVolumeRecord.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeHeading
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Text;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Depth = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Index = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") bool bStatblock = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Tag;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Uid;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Source;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Node = -1;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeRegion
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Area;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FVector2D> Points;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeImage
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FDnd5eMediaReference Resource;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FDnd5eMediaReference Thumbnail;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString ImageType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Title;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Credit;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString AltText;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString MapName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Anchor;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Width = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Height = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Node = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString GridType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 GridSize = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double GridOffsetX = 0.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double GridOffsetY = 0.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double GridScale = 1.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double GridDistance = 0.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString GridUnits;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString ParentId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") bool bAutoScale = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double OffsetX = 0.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double OffsetY = 0.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double ScaleX = 1.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") double ScaleY = 1.0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FDnd5eVolumeRegion> Regions;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeNode
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Kind;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Field;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Anchor;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Page;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Title;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Text;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString JsonPointer;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Parent = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Depth = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 ImageIndex = -1;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeLink
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 Node = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Label;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FGameplayTag DocumentKind;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString DocumentId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 ChapterIndex = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString SectionName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 SectionIndex = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Area;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString SourceReference;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeChapter
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Title;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString OrdinalType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Identifier;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FDnd5eVolumeHeading> Headings;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FDnd5eVolumeNode> Nodes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FDnd5eVolumeImage> Images;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FDnd5eVolumeLink> Links;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString JsonPointer;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString SourceJson;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString DocumentId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Group;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Author;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Published;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Revised;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString ParentSource;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString CoverCredit;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString Storyline;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 PublishedOrder = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 StartLevel = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 EndLevel = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FString> Aliases;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FDnd5eMediaReference Cover;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") TArray<FDnd5eVolumeChapter> Chapters;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString BodyFile;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FString SourceRecordJson;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVolumeLocation
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") FDnd5eRecordId RecordId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 ChapterIndex = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 NodeIndex = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Volume") int32 ImageIndex = -1;
};

namespace Dnd5e::Volume
{
 DND5E_API bool IsCategory(FGameplayTag Kind);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Identity,FDnd5eRecordId& Out);
 DND5E_API int32 FindHeading(const FDnd5eVolumeChapter& Chapter,const FString& Title,int32 Occurrence=-1);
 DND5E_API int32 FindHeadingFallback(const FDnd5eVolumeChapter& Chapter,const FDnd5eVolumeHeading& Heading);
 DND5E_API bool ContainsPoint(const FDnd5eVolumeRegion& Region,FVector2D Point);
}
