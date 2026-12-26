#pragma once
#include "CoreMinimal.h"
#include "Life/Dnd5eLifeRecord.h"
#include "UObject/Object.h"
#include "Dnd5eLifeBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eLifeBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Life") FDnd5eLifeRecord Record;
};
