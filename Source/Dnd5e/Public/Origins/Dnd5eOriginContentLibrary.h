// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eOriginContentLibrary.generated.h"
UCLASS()
class DND5E_API UDnd5eOriginContentLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") static bool CollectOriginReferences(const FDnd5eOriginRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
