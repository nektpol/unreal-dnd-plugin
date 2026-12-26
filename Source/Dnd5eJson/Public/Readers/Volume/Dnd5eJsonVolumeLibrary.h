// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Volume/Dnd5eJsonVolumeReader.h"
#include "Catalog/Volume/Dnd5eVolumeCatalogObject.h"
#include "Dnd5eJsonVolumeLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonVolumeLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") static FDnd5eJsonVolumeReadResult BuildCatalog(UDnd5eVolumeCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") static FDnd5eJsonVolumeReadResult LoadCatalog(UDnd5eVolumeCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
