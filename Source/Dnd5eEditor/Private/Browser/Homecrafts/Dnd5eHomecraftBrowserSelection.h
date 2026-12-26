#pragma once
#include "CoreMinimal.h"
#include "Homecrafts/Dnd5eHomecraftRecord.h"
#include "UObject/Object.h"
#include "Dnd5eHomecraftBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eHomecraftBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Homecrafts") FDnd5eHomecraftRecord Record;
};
