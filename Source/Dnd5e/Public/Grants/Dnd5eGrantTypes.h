// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Content/Dnd5eContentType.h"
#include "Records/Dnd5eRecordSelector.h"
#include "Values/Dnd5eAbilityScoreMinimum.h"
#include "Dnd5eGrantTypes.generated.h"

UENUM(BlueprintType)
enum class EDnd5eProficiencyDomain : uint8 { Unspecified, Skill, Weapon, Armor, Tool };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eAbilityGroup
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FGameplayTagContainer Abilities;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eAbilityMinimumGroup
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eAbilityScoreMinimum> Minimums;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eAbilityRequirements
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eAbilityScoreMinimum> AllOf;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eAbilityMinimumGroup> AnyGroups;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eContentBlock> Entries;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eProficiencyChoice
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Count = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FString> From;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bFromPools = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Pool;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Filter;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bAll = false;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eProficiencyOption
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FString> Fixed;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eProficiencyChoice> Choices;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eProficiencyDisplay
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Proficiency;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eInlineContent> Display;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bOptional = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eProficiencyGrant
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eProficiencyDomain Domain = EDnd5eProficiencyDomain::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eProficiencyOption> Alternatives;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eProficiencyDisplay> Display;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eGrantProgressionStep
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Level = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Count = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eRecordSelector> Required;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eGrantProgression
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FGameplayTag Category;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString FilterField;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FString> Filters;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bDense = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bHasWildcardCount = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 WildcardCount = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eGrantProgressionStep> Steps;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

namespace Dnd5e::Grants
{
 DND5E_API bool ValidatePrimaryAbilities(const TArray<FDnd5eAbilityGroup>& Values);
 DND5E_API bool ValidateProficiencies(const TArray<FDnd5eProficiencyGrant>& Values);
 DND5E_API bool ValidateRequirements(const FDnd5eAbilityRequirements& Value);
 DND5E_API bool ValidateProgressions(const TArray<FDnd5eGrantProgression>& Values);
}
