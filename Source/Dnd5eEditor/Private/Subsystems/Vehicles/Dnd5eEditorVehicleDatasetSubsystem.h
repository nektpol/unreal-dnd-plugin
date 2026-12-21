// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Vehicles/Dnd5eJsonVehicleLibrary.h"
#include "Dnd5eEditorVehicleDatasetSubsystem.generated.h"

struct FDnd5eEditorVehicleLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorVehicleDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorVehicleLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary);
 UDnd5eVehicleCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorVehicleLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eVehicleCatalogObject> Catalog;
 FDnd5eEditorVehicleLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
