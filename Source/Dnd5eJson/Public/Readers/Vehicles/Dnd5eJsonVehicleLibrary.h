// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Vehicles/Dnd5eJsonVehicleReader.h"
#include "Catalog/Vehicles/Dnd5eVehicleCatalogObject.h"
#include "Dnd5eJsonVehicleLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonVehicleLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") static FDnd5eJsonVehicleReadResult BuildCatalog(UDnd5eVehicleCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Vehicles") static FDnd5eJsonVehicleReadResult LoadCatalog(UDnd5eVehicleCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
