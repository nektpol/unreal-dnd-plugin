#pragma once
#include "CoreMinimal.h"
#include "Deities/Dnd5eDeityRecord.h"
#include "UObject/Object.h"
#include "Dnd5eDeityBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eDeityBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Deities") FDnd5eDeityRecord Record;
};
