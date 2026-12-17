#pragma once
#include "CoreMinimal.h"
#include "Objects/Dnd5eObjectRecord.h"
#include "UObject/Object.h"
#include "Dnd5eObjectBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eObjectBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Object") FDnd5eObjectRecord Record;
};
