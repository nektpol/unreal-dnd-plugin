// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Bestiary/Dnd5eCreatureTypes.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "Dnd5eObjectRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eObjectKind : uint8 { Unspecified, Generic, SiegeWeapon, Other };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eObjectStat
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") bool bHasValue = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") int32 Value = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eInlineContent> Special;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eObjectAbility
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FGameplayTag Ability;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") int32 Score = 0;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eObjectAction
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eInlineContent> Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FGameplayTag AttackMode;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eContentBlock> AttackEntries;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eContentBlock> HitEntries;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eObjectRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") EDnd5eObjectKind Kind = EDnd5eObjectKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") bool bIsNpc = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") bool bVariableSize = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<EDnd5eSize> Sizes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eObjectStat ArmorClass;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eObjectStat HitPoints;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eOriginSpeed> Speeds;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eObjectAbility> Abilities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FString> Senses;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eCreatureDefenseList DamageVulnerabilities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eCreatureDefenseList DamageResistances;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eCreatureDefenseList DamageImmunities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eCreatureDefenseList ConditionImmunities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eObjectAction> Actions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eMediaReference Token;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") bool bCustomToken = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FString TokenCredit;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eMediaReference> AlternateTokens;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Object") FString SourceRecordJson;
};

namespace Dnd5e::Objects
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
