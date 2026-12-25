// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Deities/Dnd5eJsonDeityLibrary.h"
#include "Readers/Rewards/Dnd5eJsonRewardLibrary.h"
#include "Dnd5eEditorDeityDatasetSubsystem.generated.h"

struct FDnd5eEditorDeityLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorDeityDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorDeityLoadResult& LoadSelection(const FString& Root,const FString& Namespace,const FString& RewardRoot=TEXT(""));
 UDnd5eDeityCatalogObject* GetCatalog() const { return Catalog; }
 UDnd5eRewardCatalogObject* GetRewardCatalog() const { return Rewards; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorDeityLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eDeityCatalogObject> Catalog;
 UPROPERTY(Transient) TObjectPtr<UDnd5eRewardCatalogObject> Rewards;
 FDnd5eEditorDeityLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
