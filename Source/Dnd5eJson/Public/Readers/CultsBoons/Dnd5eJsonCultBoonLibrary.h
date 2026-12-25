// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/CultsBoons/Dnd5eJsonCultBoonReader.h"
#include "Catalog/CultsBoons/Dnd5eCultBoonCatalogObject.h"
#include "Dnd5eJsonCultBoonLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonCultBoonLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") static FDnd5eJsonCultBoonReadResult BuildCatalog(UDnd5eCultBoonCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Cults and Boons") static FDnd5eJsonCultBoonReadResult LoadCatalog(UDnd5eCultBoonCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
