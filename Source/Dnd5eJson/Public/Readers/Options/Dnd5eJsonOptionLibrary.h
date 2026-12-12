#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Options/Dnd5eJsonOptionReader.h"
#include "Catalog/Options/Dnd5eOptionCatalogObject.h"
#include "Dnd5eJsonOptionLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonOptionLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") static FDnd5eJsonOptionReadResult BuildCatalog(UDnd5eOptionCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") static FDnd5eJsonOptionReadResult LoadCatalog(UDnd5eOptionCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
