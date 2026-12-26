// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Homecrafts/Dnd5eJsonHomecraftReader.h"
#include "Catalog/Homecrafts/Dnd5eHomecraftCatalogObject.h"
#include "Dnd5eJsonHomecraftLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonHomecraftLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") static FDnd5eJsonHomecraftReadResult BuildCatalog(UDnd5eHomecraftCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Homecraft") static FDnd5eJsonHomecraftReadResult LoadCatalog(UDnd5eHomecraftCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
