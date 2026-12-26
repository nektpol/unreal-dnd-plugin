#pragma once
#include "CoreMinimal.h"
#include "Tables/Dnd5eTableRecord.h"
#include "UObject/Object.h"
#include "Dnd5eTableBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eTableBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Tables") FDnd5eTableRecord Record;
};
