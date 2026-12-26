// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Encounter/Dnd5eJsonEncounterLibrary.h"
#include "Dnd5eEditorEncounterDatasetSubsystem.generated.h"

struct FDnd5eEditorEncounterLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorEncounterDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorEncounterLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5eEncounterCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorEncounterLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eEncounterCatalogObject> Catalog;
 FDnd5eEditorEncounterLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
