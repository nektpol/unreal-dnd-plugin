#pragma once
#include "CoreMinimal.h"
#include "Decks/Dnd5eDeckRecord.h"
#include "UObject/Object.h"
#include "Dnd5eDeckBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5eDeckBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Decks") FDnd5eDeckRecord Record;
};
