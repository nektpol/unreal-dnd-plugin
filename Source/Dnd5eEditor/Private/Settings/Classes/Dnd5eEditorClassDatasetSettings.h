// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Dnd5eEditorClassDatasetSettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="Dnd5e Classes"))
class UDnd5eEditorClassDatasetSettings : public UDeveloperSettings
{
 GENERATED_BODY()
public:
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FDirectoryPath DatasetRoot;
 UPROPERTY(Config, EditAnywhere, Category="Dataset") FString DatasetNamespace = TEXT("local-classes");
 UPROPERTY(Config, EditAnywhere, Category="Dataset") bool bIncludeSupplementary = true;
 UPROPERTY(Config, EditAnywhere, Category="Options") bool bLoadCharacterOptions = true;
 UPROPERTY(Config, EditAnywhere, Category="Options") FDirectoryPath OptionDatasetRoot;
 UPROPERTY(Config, EditAnywhere, Category="Artwork") FDirectoryPath ArtworkRoot;
 virtual FName GetContainerName() const override { return TEXT("Editor"); }
 virtual FName GetCategoryName() const override { return TEXT("General"); }
 virtual FName GetSectionName() const override { return TEXT("Dnd5eClassDataset"); }
};
