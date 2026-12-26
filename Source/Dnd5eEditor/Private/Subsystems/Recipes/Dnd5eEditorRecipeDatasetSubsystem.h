// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Recipes/Dnd5eJsonRecipeLibrary.h"
#include "Dnd5eEditorRecipeDatasetSubsystem.generated.h"

struct FDnd5eEditorRecipeLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorRecipeDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorRecipeLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary);
 UDnd5eRecipeCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorRecipeLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eRecipeCatalogObject> Catalog;
 FDnd5eEditorRecipeLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
