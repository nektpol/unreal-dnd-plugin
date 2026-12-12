// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Values/Dnd5eSize.h"
#include "Values/Dnd5eMediaReference.h"
#include "Dnd5eOriginRecord.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOriginSpeed
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString Mode;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") bool bEqualsWalk = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eDistance Distance;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eSpeciesTraits
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<EDnd5eSize> Sizes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") bool bVariableSize = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eContentBlock> SizeDescription;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eOriginSpeed> Speeds;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FString> CreatureTypes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FString> CreatureTypeTags;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString Lineage;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") bool bIsLineage = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") int32 MatureYears = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") int32 MaximumYears = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") int32 BaseHeightInches = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") int32 BaseWeightPounds = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString HeightModifier;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString WeightModifier;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eMediaReference Pronunciation;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOriginFeatChoice
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eRecordSelector Fixed;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FString> Categories;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") int32 Count = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOriginRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString Edition;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") bool bIsSubspecies = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString SubspeciesName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eRecordId ParentSpecies;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FString> OverwrittenFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eSpeciesTraits Species;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<int32> FeatureBlockIndices;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eOptionPrerequisite> Prerequisites;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eAbilityIncreaseOption> AbilityIncreases;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eOptionGrant> Grants;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eOptionSense> Senses;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FString> TraitLabels;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eSpellGrantSet> AdditionalSpells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eOriginFeatChoice> FeatAlternatives;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FString> FromFeature;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eStartingEquipment StartingEquipment;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eRecordProvenance> AdditionalSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") bool bIsGeneratedVersion = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FDnd5eRecordId VersionParent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString SourceRecordJson;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Origin") FString VersionDeclarationJson;
};

namespace Dnd5e::Origins
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
