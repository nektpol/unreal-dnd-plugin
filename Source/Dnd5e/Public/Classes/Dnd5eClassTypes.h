// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Records/Dnd5eRecordSelector.h"
#include "Records/Dnd5eRecordHeader.h"
#include "Values/Dnd5eNumber.h"
#include "Dnd5eClassTypes.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eSubclassSelector
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString ClassName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bHasClassSource = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString ClassSourceId;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eClassFeatureLink
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordSelector DeclaredSelector;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordSelector EffectiveSelector;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eRecordId TargetId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString SourceUid;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bAppliedSourceDefaults = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bGainSubclassFeature = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") bool bGainSubclassFeatureHasContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eInlineContent> TableDisplayName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eClassProgression
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString Field;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") TArray<FDnd5eNumber> Values;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eContentMetadata Metadata;
};

// Explicit coverage gap: source declarations whose semantic models are a later batch.
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eClassPreservedField
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString Field;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FString SourceJson;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Class") FDnd5eContentMetadata Metadata;
};

namespace Dnd5e::Classes
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, FDnd5eRecordId& Out);
 DND5E_API bool ParseFeatureUid(const FString& Uid, FGameplayTag Category, bool bApplySourceDefaults, FDnd5eRecordSelector& Out);
 DND5E_API bool CompleteSelector(const FDnd5eRecordSelector& Declared, FDnd5eRecordSelector& Out);
}
