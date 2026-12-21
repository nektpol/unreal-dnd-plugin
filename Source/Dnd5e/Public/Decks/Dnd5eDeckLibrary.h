// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Decks/Dnd5eDeckRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eDeckLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eDeckLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintPure, Category="Dnd5e|Decks")
 static FString GetCardSet(const FDnd5eRecordSelector& Selector);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Decks")
 static int32 CountCards(const FDnd5eDeckRecord& Deck);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks")
 static bool CollectDeckReferences(const FDnd5eDeckRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
};
