// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Values/Dnd5eNumber.h"
#include "Content/Dnd5eSupplementaryContent.h"
#include "Dnd5eRecipeRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eRecipeDiet : uint8 { Unspecified, Vegan, Vegetarian, Omnivore };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eRecipeLine
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FString SourceText;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eNumber> Amounts;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eInlineContent> Display;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eRecipeGroup
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eInlineContent> Heading;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eRecipeLine> Lines;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eRecipeServings
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") int32 Exact = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") int32 Minimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") int32 Maximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eInlineContent> Note;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eRecipeRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FString> Aliases;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FString RecipeType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FString> DishTypes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") EDnd5eRecipeDiet Diet = EDnd5eRecipeDiet::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FString> AllergenGroups;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FString> MiscTags;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FString Makes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FDnd5eRecipeServings Serves;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eRecipeGroup> Ingredients;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eRecipeLine> Equipment;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eContentBlock> Instructions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eContentBlock> CooksNotes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Recipe") FString SourceRecordJson;
};

namespace Dnd5e::Recipes
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
