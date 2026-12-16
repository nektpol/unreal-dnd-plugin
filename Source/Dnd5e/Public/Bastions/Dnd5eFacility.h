// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Dnd5eFacility.generated.h"

UENUM(BlueprintType)
enum class EDnd5eFacilityKind : uint8 { Unspecified, Basic, Special };

UENUM(BlueprintType)
enum class EDnd5eFacilitySpace : uint8 { Unspecified, Cramped, Roomy, Vast };

UENUM(BlueprintType)
enum class EDnd5eFacilityOrder : uint8 { Unspecified, Craft, Empower, Harvest, Recruit, Research, Trade };

UENUM(BlueprintType)
enum class EDnd5eHirelingCountKind : uint8 { Unspecified, Exact, Minimum, Range };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eFacilityStaffing
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") EDnd5eFacilitySpace Space = EDnd5eFacilitySpace::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") EDnd5eHirelingCountKind Kind = EDnd5eHirelingCountKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") int32 Count = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility", meta=(EditCondition="Kind == EDnd5eHirelingCountKind::Range")) int32 Maximum = 0;
};

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eFacility
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") FDnd5eRecordHeader Header;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") FDnd5eRecordSelector Identity;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") EDnd5eFacilityKind Kind = EDnd5eFacilityKind::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") int32 Level = 0;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") TArray<EDnd5eFacilitySpace> Spaces;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") TArray<FDnd5eFacilityStaffing> Hirelings;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") TArray<EDnd5eFacilityOrder> Orders;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") TArray<FDnd5eOptionPrerequisite> Prerequisites;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") TArray<FDnd5eContentBlock> Description;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") EDnd5eDataAvailability SupplementaryTextHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") EDnd5eDataAvailability SupplementaryImagesHint = EDnd5eDataAvailability::Unknown;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") bool bHasSupplementaryContent = false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") FDnd5eSupplementaryContent SupplementaryContent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") TArray<FDnd5eOptionExtension> PreservedFields;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Facility") FString SourceRecordJson;
};

namespace Dnd5e::Bastions
{
 DND5E_API bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out);
}
