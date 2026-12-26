#pragma once
#include "CoreMinimal.h"
#include "Loot/Dnd5eLootRecord.h"
#include "UObject/Object.h"
#include "Dnd5eLootBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eLootBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Loot") FDnd5eLootRecord Record;
};
