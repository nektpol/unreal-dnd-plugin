// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Loot/Dnd5eLootRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eLootLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eLootLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot")
 static bool FindLootRow(const FDnd5eLootRecord& Record,int32 Roll,FDnd5eLootRow& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Loot")
 static bool FindLootSubrow(const FDnd5eLootRow& Row,int32 Roll,FDnd5eLootEntry& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Loot")
 static bool FindLootType(const FDnd5eLootGrant& Grant,int32 Roll,FDnd5eLootTypeOption& Out);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot")
 static bool CollectLootReferences(const FDnd5eLootRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
