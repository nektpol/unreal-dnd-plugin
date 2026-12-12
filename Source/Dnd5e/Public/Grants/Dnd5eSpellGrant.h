// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Content/Dnd5eContentType.h"
#include "Records/Dnd5eRecordSelector.h"
#include "Dnd5eSpellGrant.generated.h"

UENUM(BlueprintType)
enum class EDnd5eSpellGrantMode : uint8 { Unspecified, Known, Innate, Prepared, Expanded };

UENUM(BlueprintType)
enum class EDnd5eSpellGrantUnlock : uint8 { Unspecified, Level, SpellLevel };

UENUM(BlueprintType)
enum class EDnd5eSpellGrantUsageKind : uint8 { Unspecified, AtWill, Ritual, Daily, Rest, Resource, Limited };

UENUM(BlueprintType)
enum class EDnd5eSpellGrantSelection : uint8 { Unspecified, Specific, Choose, All };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eGrantedSpell
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eRecordSelector Selector;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString SourceUid;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bHasCastLevel = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 CastLevel = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eSpellGrantUsage
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eSpellGrantUsageKind Kind = EDnd5eSpellGrantUsageKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bHasCount = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Count = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FGameplayTag CountAbility;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bUseProficiencyBonus = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bEach = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString GroupKey;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eSpellGrant
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eSpellGrantMode Mode = EDnd5eSpellGrantMode::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eSpellGrantUnlock Unlock = EDnd5eSpellGrantUnlock::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Level = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eSpellGrantUsage Usage;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eSpellGrantSelection Selection = EDnd5eSpellGrantSelection::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Count = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bHasFilter = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Filter;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eGrantedSpell> Spells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eSpellGrantSet
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FGameplayTag Ability;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FGameplayTagContainer AbilityChoices;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bInheritAbility = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString ResourceName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eSpellGrant> Grants;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eFixedSpellProgression
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Level = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 SpellLevel = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Count = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

namespace Dnd5e::Grants
{
 DND5E_API bool ValidateSpellGrants(const TArray<FDnd5eSpellGrantSet>& Values);
 DND5E_API bool ValidateFixedSpells(const TArray<FDnd5eFixedSpellProgression>& Values);
}
