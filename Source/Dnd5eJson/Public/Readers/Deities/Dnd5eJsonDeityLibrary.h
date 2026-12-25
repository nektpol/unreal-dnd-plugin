// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Deities/Dnd5eJsonDeityReader.h"
#include "Catalog/Deities/Dnd5eDeityCatalogObject.h"
#include "Dnd5eJsonDeityLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonDeityLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") static FDnd5eJsonDeityReadResult BuildCatalog(UDnd5eDeityCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Deities") static FDnd5eJsonDeityReadResult LoadCatalog(UDnd5eDeityCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
