// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Encounter/Dnd5eJsonEncounterReader.h"
#include "Catalog/Encounter/Dnd5eEncounterCatalogObject.h"
#include "Dnd5eJsonEncounterLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonEncounterLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") static FDnd5eJsonEncounterReadResult BuildCatalog(UDnd5eEncounterCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Encounter") static FDnd5eJsonEncounterReadResult LoadCatalog(UDnd5eEncounterCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
