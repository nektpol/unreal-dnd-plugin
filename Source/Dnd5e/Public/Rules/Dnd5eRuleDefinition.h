// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Records/Dnd5eRecordHeader.h"
#include "Records/Dnd5eRecordRelationship.h"
#include "Records/Dnd5eRecordSelector.h"
#include "Content/Dnd5eSupplementaryContent.h"
#include "Values/Dnd5eCastingTime.h"
#include "Values/Dnd5eMediaReference.h"
#include "Dnd5eRuleDefinition.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eActionTiming
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FDnd5eCastingTime Time;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString Special;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eActionDefinitionDetails
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") bool bHasTiming = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eActionTiming> Times;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eRecordSelector> RelatedActions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") bool bHasVariantRule = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FDnd5eRecordSelector VariantRule;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eSkillDefinitionDetails
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FGameplayTag Ability;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDiseaseDefinitionDetails
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString Type;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLanguageDefinitionDetails
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString Type;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString Script;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FDnd5eRecordSelector ScriptSelector;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eInlineContent> Origin;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eContentBlock> TypicalSpeakers;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FString> Dialects;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eMediaReference> Fonts;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLanguageScriptDefinitionDetails
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eMediaReference> Fonts;
};

// Header.RecordId.Category determines the exact Details type. Conditions, statuses and senses have no Details payload.
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eRuleDefinition
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eRecordRelationship> Relationships;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FInstancedStruct Details;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FDnd5eRecordProvenance> AdditionalSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString SourceRecordJson;
};

namespace Dnd5e::Rules
{
 DND5E_API bool IsDefinitionCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& DatasetNamespace, FGameplayTag Category, const FString& Name, const FString& SourceId, FDnd5eRecordId& Out);
 DND5E_API bool TryMakeReprintId(const FString& DatasetNamespace, const FDnd5eRecordSelector& Target, FDnd5eRecordId& Out);
 DND5E_API bool HasValidDetails(const FDnd5eRuleDefinition& Definition);
}
