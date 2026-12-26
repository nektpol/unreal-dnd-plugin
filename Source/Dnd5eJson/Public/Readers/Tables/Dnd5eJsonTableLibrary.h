// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Tables/Dnd5eJsonTableReader.h"
#include "Catalog/Tables/Dnd5eTableCatalogObject.h"
#include "Dnd5eJsonTableLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonTableLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") static FDnd5eJsonTableReadResult BuildCatalog(UDnd5eTableCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Table") static FDnd5eJsonTableReadResult LoadCatalog(UDnd5eTableCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeGenerated);
};
