// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Deities/Dnd5eDeityRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eDeityLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eDeityLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintPure, Category="Dnd5e|Deities")
 static FString GetPantheon(const FDnd5eRecordSelector& Selector);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Deities")
 static FDnd5eRecordSelector MakeDeitySelector(const FString& Name,const FString& Pantheon,const FString& Source);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities")
 static bool CollectDeityReferences(const FDnd5eDeityRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
