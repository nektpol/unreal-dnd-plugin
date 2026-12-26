// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Encounter/Dnd5eEncounterRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Catalog/Dnd5eCreatureCatalogObject.h"
#include "Dnd5eEncounterLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eEncounterLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter")
 static TArray<FDnd5eRecordId> FindEncounterCreatures(const UDnd5eCreatureCatalogObject* Bestiary,const FDnd5eRecordSelector& Target);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter")
 static bool FindEncounterRow(const FDnd5eEncounterTable& Table,int32 Roll,FDnd5eEncounterRow& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Encounter")
 static TArray<int32> FindEncounterTables(const FDnd5eEncounterRecord& Record,int32 Level);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter")
 static bool CollectEncounterReferences(const FDnd5eEncounterRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
