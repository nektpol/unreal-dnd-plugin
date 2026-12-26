// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Life/Dnd5eJsonLifeLibrary.h"
#include "Dnd5eEditorLifeDatasetSubsystem.generated.h"

struct FDnd5eEditorLifeLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorLifeDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorLifeLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5eLifeCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorLifeLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eLifeCatalogObject> Catalog;
 FDnd5eEditorLifeLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
