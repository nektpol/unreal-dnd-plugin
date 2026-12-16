// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Psionics/Dnd5eJsonPsionicReader.h"
#include "Catalog/Psionics/Dnd5ePsionicCatalogObject.h"
#include "Dnd5eJsonPsionicLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonPsionicLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") static FDnd5eJsonPsionicReadResult BuildCatalog(UDnd5ePsionicCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Psionic") static FDnd5eJsonPsionicReadResult LoadCatalog(UDnd5ePsionicCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace);
};
