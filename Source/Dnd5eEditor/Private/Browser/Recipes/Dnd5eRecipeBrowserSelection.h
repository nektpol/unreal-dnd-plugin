#pragma once
#include "CoreMinimal.h"
#include "Recipes/Dnd5eRecipeRecord.h"
#include "UObject/Object.h"
#include "Dnd5eRecipeBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eRecipeBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Recipes") FDnd5eRecipeRecord Record;
};
