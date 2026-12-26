// Developed by Neko Creative Technologies

#pragma once
#include "CoreMinimal.h"
#include "Content/Dnd5eContentType.h"
#include "Items/Dnd5eItemTypes.h"
#include "Records/Dnd5eRecordHeader.h"
#include "Records/Dnd5eRecordSelector.h"
#include "Values/Dnd5eNumber.h"
#include "Dnd5eItemSourceDetails.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemLight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber Bright;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber Dim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString Shape;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemSpeedModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString Operation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString Movement;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber Amount;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString EqualToMovement;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemCapacityLimit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eRecordSelector Item;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber Count;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemCapacityEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eItemCapacityLimit> Limits;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemCapacity
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eNumber> Weight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eNumber> Volume;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eItemCapacityEntry> Items;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bWeightless = false;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemTransport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber CargoCapacity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber PassengerCapacity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber Crew;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber MinimumCrew;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber MaximumCrew;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber ShippingCost;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber TravelCost;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber ArmorClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber DamageThreshold;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber HitPoints;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber Speed;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eItemSourceDetails
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eContentBlock> AdditionalEntries;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eRecordProvenance> AdditionalSources;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString Age;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eRecordSelector Ammunition;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString FocusType;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bFocusForAllClasses = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> FocusClasses;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> Groups;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> WeaponAndAmmunitionKinds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> MiscellaneousTags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString ValueRarity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString Detail;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FString SecondaryDetail;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bAtomicPackContents = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bAmmunitionVariant = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bCursed = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bFirearm = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bGrantsLanguage = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bGrantsProficiency = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bHasReferencesHint = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bSentient = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bStaff = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bTattoo = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	bool bWondrous = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber BarLength;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber BarWidth;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber BarHeight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber CarryingCapacity;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber CriticalThreshold;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eNumber SpellScrollLevel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eItemCapacity Container;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eItemTransport Transport;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> ClassFeatures;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> OptionalFeatures;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FString> PoisonTypes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eRecordSelector> Decks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eRecordSelector> Vehicles;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eItemLight> Light;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	TArray<FDnd5eItemSpeedModifier> SpeedModifiers;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dnd5e|Item")
	FDnd5eItemDefinitionSelector AlternativeType;
};
