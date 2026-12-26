// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Dnd5eEditorLootDatasetSettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="Dnd5e Loot"))
class UDnd5eEditorLootDatasetSettings : public UDeveloperSettings
{
 GENERATED_BODY()
public:
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FDirectoryPath DatasetRoot;
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FString DatasetNamespace = TEXT("local-loot");
 virtual FName GetContainerName() const override { return TEXT("Editor"); }
 virtual FName GetCategoryName() const override { return TEXT("General"); }
 virtual FName GetSectionName() const override { return TEXT("Dnd5eLootDataset"); }
};
