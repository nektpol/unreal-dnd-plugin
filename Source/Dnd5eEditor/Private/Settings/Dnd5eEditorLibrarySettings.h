// Developed by Neko Creative Technologies
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Dnd5eEditorLibrarySettings.generated.h"

UCLASS(Config=EditorPerProjectUserSettings, meta=(DisplayName="Dnd5e Library"))
class UDnd5eEditorLibrarySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category="Library", meta=(ToolTip="Select the 5e.tools data directory containing races.json, spells, class, book and adventure."))
	FDirectoryPath DatasetRoot;

	UPROPERTY(Config, EditAnywhere, Category="Library")
	FString DatasetNamespace = TEXT("local-library");

	UPROPERTY(Config, EditAnywhere, Category="Library", meta=(ToolTip="Select the local image pack's img directory."))
	FDirectoryPath ArtworkRoot;

	UPROPERTY(Config, EditAnywhere, Category="Library")
	bool bIncludeSupplementary = true;

	virtual FName GetContainerName() const override { return TEXT("Editor"); }
	virtual FName GetCategoryName() const override { return TEXT("General"); }
	virtual FName GetSectionName() const override { return TEXT("Dnd5eLibrary"); }

	// Reads and validates the common profile before changing any browser settings.
	bool ResolveFiles(TArray<FFilePath>& SpellFiles, TArray<FFilePath>& SpellFluffFiles, FText& Error) const;
	bool ApplyToBrowsers(FText& Error);
};
