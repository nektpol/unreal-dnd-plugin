// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Dnd5eVariantRuleDetails.generated.h"

UENUM(BlueprintType)
enum class EDnd5eVariantRuleType : uint8
{
 Unspecified, Core, Optional, Prerelease, Variant, VariantOptional, VariantVariant, Unknown
};

UENUM(BlueprintType)
enum class EDnd5eVariantRuleLayout : uint8 { Unspecified, Entries, Section };

USTRUCT(BlueprintType)
struct DND5E_API FDnd5eVariantRuleDetails
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") EDnd5eVariantRuleType RuleType = EDnd5eVariantRuleType::Unspecified;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") EDnd5eVariantRuleLayout Layout = EDnd5eVariantRuleLayout::Unspecified;
};
