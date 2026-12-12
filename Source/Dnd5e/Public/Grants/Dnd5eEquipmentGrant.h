// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Content/Dnd5eContentType.h"
#include "Records/Dnd5eRecordSelector.h"
#include "Values/Dnd5eMoney.h"
#include "Dnd5eEquipmentGrant.generated.h"

UENUM(BlueprintType)
enum class EDnd5eEquipmentGrantKind : uint8 { Unspecified, Item, CategoryChoice, Money, Special };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEquipmentGrant
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eEquipmentGrantKind Kind = EDnd5eEquipmentGrantKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eRecordSelector Item;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") int32 Quantity = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FString> EquipmentTypes;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eMoney> Money;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString SpecialText;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString DisplayName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eMoney> ContainedMoney;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eMoney> Worth;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEquipmentBundle
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FString Label;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eEquipmentGrant> Items;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eEquipmentChoice
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bChoose = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eEquipmentBundle> Options;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eStartingEquipment
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bHasAdditionalFromBackground = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bAdditionalFromBackground = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eContentBlock> DefaultDescription;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eContentBlock> Entries;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") bool bHasGoldAlternative = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eInlineContent> GoldAlternative;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") EDnd5eCurrency AlternativeCurrency = EDnd5eCurrency::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") TArray<FDnd5eEquipmentChoice> Choices;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Grant") FDnd5eContentMetadata Metadata;
};

namespace Dnd5e::Grants
{
 DND5E_API bool ValidateEquipment(const FDnd5eStartingEquipment& Value);
}
