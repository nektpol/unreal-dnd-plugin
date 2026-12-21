// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Dnd5eDeckRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eDeckKind : uint8 { Unspecified, Deck, Card };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eCardSelector
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString SetName;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDeckMember
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eRecordSelector Card;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eRecordId CardId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString SourceUid;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") int32 Count = 1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") bool bReplacement = false;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDeckOutcome
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eRecordSelector Card;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FGameplayTag DocumentKind;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString DocumentId;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString AnchorId;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDeckPosition
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FString> Suits;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eDeckOutcome> Outcomes;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDeckSpread
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eRecordProvenance Origin;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eDocumentLinkContent> SeeAlso;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eDeckPosition> Positions;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eDeckOutcome> Outcomes;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDeckRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") EDnd5eDeckKind Kind = EDnd5eDeckKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eDeckMember> Cards;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eDeckSpread> Spreads;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") EDnd5eDataAvailability CardArtHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString Suit;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") int32 Value = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString ValueName;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eContentBlock Face;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FDnd5eContentBlock Back;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eRecordSelector> ReprintSelectors;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Decks") FString SourceRecordJson;
};

namespace Dnd5e::Decks
{
 DND5E_API bool IsCategory(FGameplayTag Category);
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
