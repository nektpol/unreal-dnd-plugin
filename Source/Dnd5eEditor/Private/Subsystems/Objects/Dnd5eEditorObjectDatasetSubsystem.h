// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Objects/Dnd5eJsonObjectLibrary.h"
#include "Dnd5eEditorObjectDatasetSubsystem.generated.h"

struct FDnd5eEditorObjectLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorObjectDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorObjectLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary);
 UDnd5eObjectCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorObjectLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eObjectCatalogObject> Catalog;
 FDnd5eEditorObjectLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
