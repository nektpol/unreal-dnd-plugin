// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/TrapsHazards/Dnd5eJsonTrapHazardReader.h"
#include "Catalog/TrapsHazards/Dnd5eTrapHazardCatalogObject.h"
#include "Dnd5eJsonTrapHazardLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonTrapHazardLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") static FDnd5eJsonTrapHazardReadResult BuildCatalog(UDnd5eTrapHazardCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Traps and Hazards") static FDnd5eJsonTrapHazardReadResult LoadCatalog(UDnd5eTrapHazardCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
