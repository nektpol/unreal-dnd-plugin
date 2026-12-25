// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Dnd5eEditorCultBoonDatasetSettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="Dnd5e Cults and Boons"))
class UDnd5eEditorCultBoonDatasetSettings : public UDeveloperSettings
{
 GENERATED_BODY()
public:
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FDirectoryPath DatasetRoot;
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FString DatasetNamespace = TEXT("local-cults-boons");
 virtual FName GetContainerName() const override { return TEXT("Editor"); }
 virtual FName GetCategoryName() const override { return TEXT("General"); }
 virtual FName GetSectionName() const override { return TEXT("Dnd5eCultBoonDataset"); }
};
