// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/CultsBoons/Dnd5eJsonCultBoonLibrary.h"
#include "Dnd5eEditorCultBoonDatasetSubsystem.generated.h"

struct FDnd5eEditorCultBoonLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorCultBoonDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorCultBoonLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5eCultBoonCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorCultBoonLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eCultBoonCatalogObject> Catalog;
 FDnd5eEditorCultBoonLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
