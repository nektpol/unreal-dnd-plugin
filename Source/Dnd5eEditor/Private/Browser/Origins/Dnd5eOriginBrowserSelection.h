#pragma once
#include "CoreMinimal.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "UObject/Object.h"
#include "Dnd5eOriginBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eOriginBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Origin") FDnd5eOriginRecord Record;
};
