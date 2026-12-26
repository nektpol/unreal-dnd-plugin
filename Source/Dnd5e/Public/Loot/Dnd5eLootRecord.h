// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "NativeGameplayTags.h"
#include "Dnd5eLootRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eLootKind : uint8 { Unspecified, Individual, Hoard, Dragon, Gems, ArtObjects, MagicItems, DragonMundaneItems };

UENUM(BlueprintType)
enum class EDnd5eLootCoin : uint8 { Unspecified, Copper, Silver, Electrum, Gold, Platinum };

UENUM(BlueprintType)
enum class EDnd5eLootChoiceKind : uint8 { None, Items, Generic, Group, Matching };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootAmount
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString Expression;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 DiceCount = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 DieSize = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 Multiplier = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 Modifier = 0;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootCurrency
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") EDnd5eLootCoin Coin = EDnd5eLootCoin::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eLootAmount Amount;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootTypeOption
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 Minimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 Maximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString Code;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString Rarity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString Tier;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootGrant
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") EDnd5eLootKind Kind = EDnd5eLootKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eLootAmount Amount;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString TableCode;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootTypeOption> TypeTable;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootChoice
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") EDnd5eLootChoiceKind Kind = EDnd5eLootChoiceKind::None;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eRecordSelector> Items;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString Rarity;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootEntry
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 Minimum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 Maximum = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eInlineContent> Label;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 SpellLevel = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eLootChoice Choice;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eContentMetadata Metadata;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootRow
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eLootEntry Result;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootCurrency> Coins;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootGrant> Grants;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootEntry> Subtable;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eLootRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") EDnd5eLootKind Kind = EDnd5eLootKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 CrMin = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 CrMax = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") int32 ValueGp = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString TableCode;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootCurrency> BaseCoins;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootGrant> BaseGrants;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eLootRow> Rows;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") TArray<FDnd5eRecordSelector> Reprints;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Loot") FString SourceRecordJson;
};

namespace Dnd5e::Loot
{
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Individual);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hoard);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dragon);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gems);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(ArtObjects);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(MagicItems);
 DND5E_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(DragonMundaneItems);
 DND5E_API EDnd5eLootKind KindOf(FGameplayTag Category);
 DND5E_API bool ParseAmount(const FString& Expression,FDnd5eLootAmount& Out);
 DND5E_API FString KindLabel(EDnd5eLootKind Kind);

 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
