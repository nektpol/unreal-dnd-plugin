// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Loot/Dnd5eJsonLootLibrary.h"
#include "Dnd5eEditorLootDatasetSubsystem.generated.h"

struct FDnd5eEditorLootLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorLootDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorLootLoadResult& LoadSelection(const FString& Root,const FString& Namespace);
 UDnd5eLootCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorLootLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eLootCatalogObject> Catalog;
 FDnd5eEditorLootLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
