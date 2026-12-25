// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Dnd5eEditorDeityDatasetSettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="Dnd5e Deities"))
class UDnd5eEditorDeityDatasetSettings : public UDeveloperSettings
{
 GENERATED_BODY()
public:
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FDirectoryPath DatasetRoot;
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FString DatasetNamespace = TEXT("local-deities");
 UPROPERTY(Config, EditAnywhere, Category="Rewards") bool bLoadRewards = false;
 UPROPERTY(Config, EditAnywhere, Category="Artwork") FDirectoryPath ArtworkRoot;
 virtual FName GetContainerName() const override { return TEXT("Editor"); }
 virtual FName GetCategoryName() const override { return TEXT("General"); }
 virtual FName GetSectionName() const override { return TEXT("Dnd5eDeityDataset"); }
};
