// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Content/Dnd5eSupplementaryContent.h"
#include "Dnd5eTableRecord.generated.h"

UENUM(BlueprintType)
enum class EDnd5eTableKind : uint8 { Unspecified, Table, Group };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eTableChapter
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") int32 Index = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString OrdinalType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString OrdinalIdentifier;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eTablePathEntry
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString Name;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FDnd5ePageReference Page;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eTableMember
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FDnd5eContentBlock Content;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FDnd5ePageReference Page;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString Section;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") int32 SectionIndex = -1;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") TArray<FDnd5eTablePathEntry> Path;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eTableRecord
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") EDnd5eTableKind Kind = EDnd5eTableKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FDnd5eTableChapter Chapter;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString ParentType;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString ParentUid;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") bool bIgnoreForGeneration = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") TArray<FDnd5eTableMember> Tables;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") TArray<FDnd5eRecordSelector> Reprints;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") TArray<FDnd5eRecordProvenance> OtherSources;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Table") FString SourceRecordJson;
};

namespace Dnd5e::Tables
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
