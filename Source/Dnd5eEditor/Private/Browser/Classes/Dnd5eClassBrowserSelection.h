// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Classes/Dnd5eClassRecord.h"
#include "Options/Dnd5eCharacterOption.h"
#include "UObject/Object.h"
#include "Dnd5eClassBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eClassBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Class") FDnd5eClassRecord Class;
 UPROPERTY(VisibleAnywhere, Transient, Category="Subclass") TArray<FDnd5eClassRecord> Subclasses;
 UPROPERTY(VisibleAnywhere, Transient, Category="Feature") FDnd5eClassRecord Feature;
 UPROPERTY(VisibleAnywhere, Transient, Category="Option") FDnd5eCharacterOption Option;
};
