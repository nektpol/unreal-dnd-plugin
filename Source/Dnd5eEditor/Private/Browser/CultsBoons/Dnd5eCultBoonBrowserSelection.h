#pragma once
#include "CoreMinimal.h"
#include "CultsBoons/Dnd5eCultBoonRecord.h"
#include "UObject/Object.h"
#include "Dnd5eCultBoonBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eCultBoonBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Cults and Boons") FDnd5eCultBoonRecord Record;
};
