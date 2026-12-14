// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Rewards/Dnd5eJsonRewardReader.h"
#include "Catalog/Rewards/Dnd5eRewardCatalogObject.h"
#include "Dnd5eJsonRewardLibrary.generated.h"
UCLASS()
class DND5EJSON_API UDnd5eJsonRewardLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") static FDnd5eJsonRewardReadResult BuildCatalog(UDnd5eRewardCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") static FDnd5eJsonRewardReadResult LoadCatalog(UDnd5eRewardCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary);
};
