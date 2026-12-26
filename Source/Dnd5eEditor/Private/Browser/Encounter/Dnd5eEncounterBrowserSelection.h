#pragma once
#include "CoreMinimal.h"
#include "Encounter/Dnd5eEncounterRecord.h"
#include "UObject/Object.h"
#include "Dnd5eEncounterBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eEncounterBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Encounter") FDnd5eEncounterRecord Record;
};
