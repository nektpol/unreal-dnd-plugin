// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Tables/Dnd5eJsonTableLibrary.h"
#include "Dnd5eEditorTableDatasetSubsystem.generated.h"

struct FDnd5eEditorTableLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorTableDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorTableLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeGenerated);
 UDnd5eTableCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorTableLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eTableCatalogObject> Catalog;
 FDnd5eEditorTableLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
