// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Volume/Dnd5eJsonVolumeLibrary.h"
#include "Dnd5eEditorVolumeDatasetSubsystem.generated.h"

struct FDnd5eEditorVolumeLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorVolumeDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorVolumeLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5eVolumeCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorVolumeLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eVolumeCatalogObject> Catalog;
 FDnd5eEditorVolumeLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
