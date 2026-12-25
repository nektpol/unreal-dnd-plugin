// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Dnd5eDeityRecord.generated.h"

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eDeityRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString Title;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString Category;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FGameplayTagContainer Alignment;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") TArray<FString> Domains;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString Province;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString Plane;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString Worshipers;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") TArray<FDnd5eInlineContent> Symbol;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FDnd5eContentBlock SymbolImage;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") EDnd5eDataAvailability Piety = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString ReprintAlias;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FDnd5eRecordSelector CopySource;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FDnd5eRecordSelector ExtensionOf;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") TArray<FDnd5eRecordProvenance> AdditionalSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Deities") FString SourceRecordJson;
};

namespace Dnd5e::Deities
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
