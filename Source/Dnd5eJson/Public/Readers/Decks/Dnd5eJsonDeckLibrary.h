// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Decks/Dnd5eJsonDeckReader.h"
#include "Catalog/Decks/Dnd5eDeckCatalogObject.h"
#include "Dnd5eJsonDeckLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonDeckLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") static FDnd5eJsonDeckReadResult BuildCatalog(UDnd5eDeckCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Decks") static FDnd5eJsonDeckReadResult LoadCatalog(UDnd5eDeckCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
