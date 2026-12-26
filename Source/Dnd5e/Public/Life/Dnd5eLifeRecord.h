// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "NativeGameplayTags.h"
#include "Dnd5eLifeRecord.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLifeEntry
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") int32 Minimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") int32 Maximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") bool bPercentileZero = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") TArray<FDnd5eInlineContent> Result;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLifeSection
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FString Label;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FString DiceExpression;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") int32 Maximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") bool bReasons = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") TArray<FDnd5eLifeEntry> Entries;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLifeRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") bool bHasSubject = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FDnd5eRecordSelector Subject;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") TArray<FDnd5eLifeSection> Sections;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Life") FString SourceRecordJson;
};

namespace Dnd5e::Life
{
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(NameTable);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ClassHistory);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(BackgroundHistory);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Trinkets);
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
 DND5E_API FString SubjectName(const FDnd5eRecordSelector& Identity);
 DND5E_API FGameplayTag SubjectCategory(FGameplayTag Category);
}
