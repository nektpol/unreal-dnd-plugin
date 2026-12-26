// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Life/Dnd5eJsonLifeReader.h"
#include "Catalog/Life/Dnd5eLifeCatalogObject.h"
#include "Dnd5eJsonLifeLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonLifeLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") static FDnd5eJsonLifeReadResult BuildCatalog(UDnd5eLifeCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Life") static FDnd5eJsonLifeReadResult LoadCatalog(UDnd5eLifeCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
