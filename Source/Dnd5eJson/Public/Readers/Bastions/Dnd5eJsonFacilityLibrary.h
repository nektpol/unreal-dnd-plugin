// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Bastions/Dnd5eJsonFacilityReader.h"
#include "Catalog/Bastions/Dnd5eFacilityCatalogObject.h"
#include "Dnd5eJsonFacilityLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonFacilityLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") static FDnd5eJsonFacilityReadResult BuildCatalog(UDnd5eFacilityCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Facility") static FDnd5eJsonFacilityReadResult LoadCatalog(UDnd5eFacilityCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
