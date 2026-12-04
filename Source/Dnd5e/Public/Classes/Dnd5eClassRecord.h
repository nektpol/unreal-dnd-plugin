// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Classes/Dnd5eClassTypes.h"
#include "Grants/Dnd5eGrantTypes.h"
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Grants/Dnd5eSpellGrant.h"
#include "Records/Dnd5eRecordRelationship.h"
#include "Content/Dnd5eSupplementaryContent.h"
#include "Values/Dnd5eDiceExpression.h"
#include "Dnd5eClassRecord.generated.h"

// Class, subclass, class feature or subclass feature, identified by Identity.Category.
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eClassRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString ShortName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") int32 Level = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eClassFeatureLink> Features;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eClassProgression> Progressions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eContentBlock> LevelTables;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordSelector ParentClass;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordSelector ParentSubclass;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasHitDice = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eDiceExpression HitDice;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FGameplayTagContainer SavingThrows;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FGameplayTag SpellcastingAbility;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString CasterProgression;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString PreparedSpellsExpression;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString PreparedSpellsChange;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString SubclassTitle;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bIsSidekick = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bIsVariantFeature = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasHeaderLevel = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") int32 HeaderLevel = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString FeatureType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString ConsumedResource;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasResourceAmount = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") int32 ResourceAmount = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasResourceRange = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") int32 ResourceMinimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") int32 ResourceMaximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eRecordRelationship> Relationships;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eClassPreservedField> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eAbilityGroup> PrimaryAbilities;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasStartingProficiencies = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eProficiencyGrant> StartingProficiencies;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasMulticlassing = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasMulticlassRequirements = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eAbilityRequirements MulticlassRequirements;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eProficiencyGrant> MulticlassProficiencies;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasItemMasteries = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bItemMasteries = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eGrantProgression> GrantProgressions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasStartingEquipment = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eStartingEquipment StartingEquipment;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eSpellGrantSet> AdditionalSpells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eFixedSpellProgression> FixedKnownSpells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasFixedSpellsAllowLowerLevel = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bFixedSpellsAllowLowerLevel = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasIsReprinted = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bIsReprinted = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString SourceRecordJson;
};
