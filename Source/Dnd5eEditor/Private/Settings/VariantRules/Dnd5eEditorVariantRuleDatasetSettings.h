// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Dnd5eEditorVariantRuleDatasetSettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="Dnd5e Variant Rules"))
class UDnd5eEditorVariantRuleDatasetSettings : public UDeveloperSettings
{
 GENERATED_BODY()
public:
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FDirectoryPath DatasetRoot;
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FString DatasetNamespace = TEXT("local-variant-rules");
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FDirectoryPath ArtworkRoot;
 UPROPERTY(Config, EditAnywhere, Category="Dataset") bool bLoadHazards = false;
 UPROPERTY(Config, EditAnywhere, Category="Shared Rules") bool bLoadSharedRules = false;
 UPROPERTY(Config, EditAnywhere, Category="Shared Rules", meta=(EditCondition="bLoadSharedRules")) bool bIncludeSharedRuleSupplementary = true;
 virtual FName GetContainerName() const override { return TEXT("Editor"); }
 virtual FName GetCategoryName() const override { return TEXT("General"); }
 virtual FName GetSectionName() const override { return TEXT("Dnd5eVariantRuleDataset"); }
};
