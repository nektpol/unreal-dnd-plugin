// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/TrapsHazards/Dnd5eJsonTrapHazardLibrary.h"
#include "Dnd5eEditorTrapHazardDatasetSubsystem.generated.h"

struct FDnd5eEditorTrapHazardLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorTrapHazardDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorTrapHazardLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary);
 UDnd5eTrapHazardCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorTrapHazardLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eTrapHazardCatalogObject> Catalog;
 FDnd5eEditorTrapHazardLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
