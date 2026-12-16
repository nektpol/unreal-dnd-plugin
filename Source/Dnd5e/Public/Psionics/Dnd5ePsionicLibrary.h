// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Psionics/Dnd5ePsionic.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5ePsionicLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5ePsionicLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic")
 static bool CollectPsionicReferences(const FDnd5ePsionic& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
