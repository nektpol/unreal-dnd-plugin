// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Dnd5eCultBoonRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eCultBoonKind : uint8 { Unspecified, Cult, Boon };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eCultBoonReprint
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FString SourceTag;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FString SourceUid;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FDnd5eRecordSelector Target;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eCultBoonRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") EDnd5eCultBoonKind Kind = EDnd5eCultBoonKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FString Classification;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eInlineContent> Goal;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eInlineContent> TypicalCultists;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eInlineContent> AbilityAdjustment;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eInlineContent> SignatureSpells;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eCultBoonReprint> Reprints;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Cults and Boons") FString SourceRecordJson;
};

namespace Dnd5e::CultsBoons
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
