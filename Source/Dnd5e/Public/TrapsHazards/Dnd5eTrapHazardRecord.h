// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Values/Dnd5eDuration.h"
#include "Dnd5eTrapHazardRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eTrapHazardKind : uint8 { Unspecified, MechanicalTrap, MagicalTrap, SimpleTrap, ComplexTrap, HauntedTrap, Trap, Hazard, Weather, EnvironmentalHazard, WildernessHazard, Generic, EldritchStorm };

UENUM(BlueprintType)
enum class EDnd5eThreat : uint8 { Unspecified, Setback, Nuisance, Moderate, Dangerous, Deadly };

UENUM(BlueprintType)
enum class EDnd5eTrapInitiative : uint8 { Unspecified, Count10, Count20, Counts20And10 };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eTrapHazardRating
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") int32 Tier = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") EDnd5eThreat Threat = EDnd5eThreat::Unspecified;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eTrapHazardRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") EDnd5eTrapHazardKind Kind = EDnd5eTrapHazardKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eTrapHazardRating> Ratings;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> Trigger;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eDuration> Durations;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") bool bHasHauntBonus = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") int32 HauntBonus = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> Effect;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") EDnd5eTrapInitiative Initiative = EDnd5eTrapInitiative::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eInlineContent> InitiativeNote;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> ActiveElements;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> DynamicElements;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> ConstantElements;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eContentBlock> Countermeasures;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Traps and Hazards") FString SourceRecordJson;
};

namespace Dnd5e::TrapsHazards
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
