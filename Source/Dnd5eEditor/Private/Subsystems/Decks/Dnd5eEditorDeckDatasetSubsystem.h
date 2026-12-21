// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Decks/Dnd5eJsonDeckLibrary.h"
#include "Dnd5eEditorDeckDatasetSubsystem.generated.h"

struct FDnd5eEditorDeckLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorDeckDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorDeckLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5eDeckCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorDeckLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eDeckCatalogObject> Catalog;
 FDnd5eEditorDeckLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
