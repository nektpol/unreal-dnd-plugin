#pragma once
#include "CoreMinimal.h"
#include "Rules/Dnd5eRuleDefinition.h"
#include "UObject/Object.h"
#include "Dnd5eVariantRuleBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eVariantRuleBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Variant Rules") FDnd5eRuleDefinition Record;
};
