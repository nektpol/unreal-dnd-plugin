// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Homecrafts/Dnd5eJsonHomecraftLibrary.h"
#include "Dnd5eEditorHomecraftDatasetSubsystem.generated.h"

struct FDnd5eEditorHomecraftLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorHomecraftDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorHomecraftLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary);
 UDnd5eHomecraftCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorHomecraftLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eHomecraftCatalogObject> Catalog;
 FDnd5eEditorHomecraftLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
