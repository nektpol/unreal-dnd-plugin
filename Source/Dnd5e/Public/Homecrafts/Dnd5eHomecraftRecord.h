// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Values/Dnd5eNumber.h"
#include "Content/Dnd5eSupplementaryContent.h"
#include "Dnd5eHomecraftRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eHomecraftLevel : uint8 { Unspecified, Beginner, Intermediate, Advanced };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eHomecraftDimension
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") int32 Millimeters = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FString Display;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eHomecraftSize
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FDnd5eHomecraftDimension Width;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FDnd5eHomecraftDimension Height;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eHomecraftHooks
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<double> Millimeters;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eHomecraftRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FString> Designers;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") EDnd5eHomecraftLevel Level = EDnd5eHomecraftLevel::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FString PatternType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eHomecraftSize> Sizes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FString SizeNote;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eHomecraftHooks> Hooks;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Yarn;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Notions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Gauge;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Abbreviations;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Stitches;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Notes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Instructions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eContentBlock> Finishing;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eRecordSelector> RelatedCreatures;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eRecordSelector> RelatedItems;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Homecraft") FString SourceRecordJson;
};

namespace Dnd5e::Homecrafts
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
