#pragma once
#include "CoreMinimal.h"
#include "Psionics/Dnd5ePsionic.h"
#include "UObject/Object.h"
#include "Dnd5ePsionicBrowserSelection.generated.h"

UCLASS(Transient)
class UDnd5ePsionicBrowserSelection : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere, Transient, Category="Psionic") FDnd5ePsionic Record;
};
