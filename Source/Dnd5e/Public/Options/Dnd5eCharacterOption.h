// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Grants/Dnd5eGrantTypes.h"
#include "Grants/Dnd5eSpellGrant.h"
#include "Records/Dnd5eRecordHeader.h"
#include "Content/Dnd5eSupplementaryContent.h"
#include "Values/Dnd5eDistance.h"
#include "Dnd5eCharacterOption.generated.h"

UENUM(BlueprintType)
enum class EDnd5eOptionRequirementKind : uint8 { Level, Ability, Feat, OptionalFeature, Species, Background, Spell, Proficiency, Campaign, Feature, Item, Pact, FeatCategory, ExclusiveFeatCategory, Spellcasting, Spellcasting2020, SpellcastingFeature, Other, OtherSummary, Membership, SpellcastingFocus, Expertise };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionExtension
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Field;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString SourceJson;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionRequirementChoice
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eRecordSelector Selector;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Subspecies;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Filter;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString SpellSuffix;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eInlineContent> Display;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Summary;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionProficiencyPredicate
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Domain;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Value;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bAny = false;
};
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionProficiencyAlternative
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionProficiencyPredicate> AllOf;
};
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionRequirement
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") EDnd5eOptionRequirementKind Kind = EDnd5eOptionRequirementKind::Other;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 Level = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eRecordSelector Class;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eRecordSelector Subclass;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bVisible = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bVisibleStats = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bFlag = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eAbilityMinimumGroup> AbilityAlternatives;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionRequirementChoice> Choices;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FString> Values;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionProficiencyAlternative> ProficiencyAlternatives;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eInlineContent> Display;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Summary;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionPrerequisite
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionRequirement> AllOf;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eInlineContent> Note;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eAbilityIncrease
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FGameplayTag Ability;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 Amount = 0;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eAbilityIncreaseOption
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eAbilityIncrease> Fixed;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FGameplayTagContainer ChooseFrom;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<int32> Weights;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 Count = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 Amount = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 Maximum = 20;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bHidden = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eInlineContent> Display;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionGrant
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Field;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eProficiencyOption> Alternatives;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionSense
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString Sense;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eDistance Distance;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bIsBonus = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eCharacterOption
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FString> FeatureTypes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FString> CreationTypes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString FeatCategory;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionPrerequisite> Prerequisites;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eAbilityIncreaseOption> AbilityIncreases;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionGrant> Grants;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionSense> Senses;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FString> TraitLabels;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eSpellGrantSet> AdditionalSpells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eGrantProgression> GrantProgressions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString ConsumedResource;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bHasResourceAmount = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 ResourceAmount = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bHasResourceRange = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 ResourceMinimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") int32 ResourceMaximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bHasRepeatable = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bRepeatable = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bRepeatableHidden = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bIsVariantFeature = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eRecordProvenance> AdditionalSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") bool bIsGeneratedVersion = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FDnd5eRecordId VersionParent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString SourceRecordJson;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Option") FString VersionDeclarationJson;
};

namespace Dnd5e::Options
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
