// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Psionics/Dnd5eJsonPsionicLibrary.h"
#include "Dnd5eEditorPsionicDatasetSubsystem.generated.h"

struct FDnd5eEditorPsionicLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorPsionicDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorPsionicLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5ePsionicCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorPsionicLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5ePsionicCatalogObject> Catalog;
 FDnd5eEditorPsionicLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
