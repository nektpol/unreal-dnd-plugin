// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Classes/Dnd5eClassRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eClassContentLibrary.generated.h"
UCLASS()
class DND5E_API UDnd5eClassContentLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Class") static bool CollectClassReferences(const FDnd5eClassRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
