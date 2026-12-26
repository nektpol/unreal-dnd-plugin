// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Loot/Dnd5eJsonLootReader.h"
#include "Catalog/Loot/Dnd5eLootCatalogObject.h"
#include "Dnd5eJsonLootLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonLootLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") static FDnd5eJsonLootReadResult BuildCatalog(UDnd5eLootCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Loot") static FDnd5eJsonLootReadResult LoadCatalog(UDnd5eLootCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
