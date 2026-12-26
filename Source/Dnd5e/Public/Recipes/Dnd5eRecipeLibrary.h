// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Recipes/Dnd5eRecipeRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eRecipeLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eRecipeLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipes")
 static bool CollectRecipeReferences(const FDnd5eRecipeRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
