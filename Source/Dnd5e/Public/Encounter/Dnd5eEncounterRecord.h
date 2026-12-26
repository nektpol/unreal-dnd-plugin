// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "NativeGameplayTags.h"
#include "Dnd5eEncounterRecord.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEncounterNote
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") TArray<FDnd5eInlineContent> Text;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEncounterRow
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 Minimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 Maximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") bool bPercentileZero = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") TArray<FDnd5eInlineContent> Result;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") TArray<FDnd5eInlineContent> Attitude;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEncounterTable
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FString DiceExpression;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 RollMinimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 RollMaximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 MinLevel = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 MaxLevel = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") int32 Page = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FString Caption;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FString CaptionPrefix;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FString CaptionSuffix;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") bool bRollAttitude = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") TArray<FDnd5eEncounterRow> Rows;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") TArray<FDnd5eEncounterNote> Footnotes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEncounterRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") TArray<FDnd5eEncounterTable> Tables;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Encounter") FString SourceRecordJson;
};

namespace Dnd5e::Encounter
{
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Publication);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
 DND5E_API bool DiceBounds(const FString& Expression,int32& Minimum,int32& Maximum);
}
