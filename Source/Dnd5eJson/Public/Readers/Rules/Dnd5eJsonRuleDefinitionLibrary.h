#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Readers/Rules/Dnd5eJsonRuleDefinitionReader.h"
#include "Catalog/Rules/Dnd5eRuleDefinitionCatalogObject.h"
#include "Dnd5eJsonRuleDefinitionLibrary.generated.h"

USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonRuleDefinitionLoadRequest
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString DatasetRoot;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") FString DatasetNamespace;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dnd5e|Rules") TArray<FString> Files = {
  TEXT("conditionsdiseases.json"), TEXT("actions.json"), TEXT("skills.json"), TEXT("senses.json"), TEXT("languages.json")};
};

UCLASS()
class DND5EJSON_API UDnd5eJsonRuleDefinitionLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Rules")
 static FDnd5eJsonRuleDefinitionReadResult BuildCatalog(UDnd5eRuleDefinitionCatalogObject* Catalog, const TArray<FDnd5eJsonDocument>& Documents);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Rules")
 static FDnd5eJsonRuleDefinitionReadResult LoadCatalog(UDnd5eRuleDefinitionCatalogObject* Catalog, const FDnd5eJsonRuleDefinitionLoadRequest& Request);
};
