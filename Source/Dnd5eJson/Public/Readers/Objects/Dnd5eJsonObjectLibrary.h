// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Objects/Dnd5eJsonObjectReader.h"
#include "Catalog/Objects/Dnd5eObjectCatalogObject.h"
#include "Dnd5eJsonObjectLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonObjectLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") static FDnd5eJsonObjectReadResult BuildCatalog(UDnd5eObjectCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Object") static FDnd5eJsonObjectReadResult LoadCatalog(UDnd5eObjectCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
