// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tables/Dnd5eTableRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eTableLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eTableLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Tables")
 static bool CollectTableReferences(const FDnd5eTableRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
