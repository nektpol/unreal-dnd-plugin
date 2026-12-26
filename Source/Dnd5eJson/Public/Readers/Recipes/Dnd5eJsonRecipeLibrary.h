// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Recipes/Dnd5eJsonRecipeReader.h"
#include "Catalog/Recipes/Dnd5eRecipeCatalogObject.h"
#include "Dnd5eJsonRecipeLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonRecipeLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") static FDnd5eJsonRecipeReadResult BuildCatalog(UDnd5eRecipeCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Recipe") static FDnd5eJsonRecipeReadResult LoadCatalog(UDnd5eRecipeCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
