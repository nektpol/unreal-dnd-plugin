#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Origins/Dnd5eJsonOriginReader.h"
#include "Catalog/Origins/Dnd5eOriginCatalogObject.h"
#include "Dnd5eJsonOriginLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonOriginLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") static FDnd5eJsonOriginReadResult BuildCatalog(UDnd5eOriginCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Origin") static FDnd5eJsonOriginReadResult LoadCatalog(UDnd5eOriginCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
