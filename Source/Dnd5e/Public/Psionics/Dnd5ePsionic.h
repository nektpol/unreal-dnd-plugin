// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Values/Dnd5eTimeSpan.h"
#include "Dnd5ePsionic.generated.h"

UENUM(BlueprintType)
enum class EDnd5ePsionicKind : uint8 { Unspecified, Discipline, Talent };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5ePsionicEffect
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") bool bHasCost = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic", meta=(EditCondition="bHasCost")) int32 MinCost = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic", meta=(EditCondition="bHasCost")) int32 MaxCost = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") bool bRequiresConcentration = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic", meta=(EditCondition="bRequiresConcentration")) FDnd5eTimeSpan ConcentrationDuration;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") TArray<FDnd5eContentBlock> Description;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5ePsionicMode
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") FDnd5ePsionicEffect Effect;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") TArray<FDnd5ePsionicEffect> Submodes;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5ePsionic
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") EDnd5ePsionicKind Kind = EDnd5ePsionicKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") FString Order;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") TArray<FDnd5eContentBlock> Focus;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") TArray<FDnd5ePsionicMode> Modes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Psionic") FString SourceRecordJson;
};

namespace Dnd5e::Psionics
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
