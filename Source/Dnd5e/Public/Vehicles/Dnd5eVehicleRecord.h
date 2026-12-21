// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Objects/Dnd5eObjectRecord.h"
#include "Values/Dnd5eMass.h"
#include "Values/Dnd5eMoney.h"
#include "Dnd5eVehicleRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eVehicleKind : uint8 { Unspecified, Ship, Spelljammer, InfernalWarMachine, ElementalAirship, Creature, Object, Upgrade };

UENUM(BlueprintType)
enum class EDnd5eVehicleTerrain : uint8 { Unspecified, Land, Sea, Air, Space };

UENUM(BlueprintType)
enum class EDnd5eVehicleUpgradeType : uint8 { Unspecified, ShipHull, ShipMovement, ShipWeapon, ShipFigurehead, ShipMiscellaneous, WarMachineWeapon, WarMachineArmor, WarMachineGadget };

UENUM(BlueprintType)
enum class EDnd5eVehicleComponentKind : uint8 { Unspecified, Control, Movement, Weapon, Station };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleIntegrity
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 ArmorClass = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FString> ArmorSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 HitPoints = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eDiceExpression HitPointFormula;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 DamageThreshold = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 MishapThreshold = -1;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleTravel
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") bool bHasMode = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") EDnd5eCreatureMovementMode Mode = EDnd5eCreatureMovementMode::Walk;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eDistance Speed;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eInlineContent> Condition;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eNumber MilesPerHour;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleActionThreshold
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 Actions = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 MinimumCrew = 0;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleComponentSpeed
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FString Mode;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Description;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleComponentCost
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eMoney> Cost;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eInlineContent> Note;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleComponent
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") EDnd5eVehicleComponentKind Kind = EDnd5eVehicleComponentKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eInlineContent> Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 Count = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 Crew = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<EDnd5eSize> Sizes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eVehicleIntegrity Integrity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eInlineContent> HitPointNote;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") bool bIsControl = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eVehicleComponentSpeed> Speeds;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eVehicleComponentCost> Costs;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Actions;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVehicleRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") EDnd5eVehicleKind Kind = EDnd5eVehicleKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<EDnd5eVehicleUpgradeType> UpgradeTypes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FString CreatureType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<EDnd5eVehicleTerrain> Terrain;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<EDnd5eSize> Sizes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eDistance> Dimensions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eMass Weight;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eMass CargoCapacity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eInlineContent> CargoNote;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 Crew = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eInlineContent> CrewNote;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 Passengers = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") int32 CreatureCapacity = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eMoney> Cost;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eVehicleIntegrity Integrity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eVehicleIntegrity Hull;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eObjectAbility> Abilities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eVehicleTravel> Travel;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") bool bCanHover = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eCreatureDefenseList DamageImmunities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eCreatureDefenseList ConditionImmunities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eVehicleActionThreshold> ActionThresholds;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eVehicleComponent> Components;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Traits;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Actions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> ActionStations;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eContentBlock> Reactions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eMediaReference Token;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") bool bCustomToken = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FString TokenCredit;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Vehicle") FString SourceRecordJson;
};

namespace Dnd5e::Vehicles
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
