#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Classes/Dnd5eJsonClassReader.h"
#include "Catalog/Classes/Dnd5eClassCatalogObject.h"
#include "Dnd5eJsonClassLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonClassLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Class") static FDnd5eJsonClassReadResult BuildCatalog(UDnd5eClassCatalogObject* Catalog, const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Class") static FDnd5eJsonClassReadResult LoadCatalog(UDnd5eClassCatalogObject* Catalog, const FString& DatasetRoot, const FString& DatasetNamespace, bool bIncludeSupplementary);
};
