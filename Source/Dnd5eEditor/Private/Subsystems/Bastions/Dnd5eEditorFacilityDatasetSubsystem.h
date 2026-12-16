// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Bastions/Dnd5eJsonFacilityLibrary.h"
#include "Readers/Rewards/Dnd5eJsonRewardLibrary.h"
#include "Dnd5eEditorFacilityDatasetSubsystem.generated.h"

struct FDnd5eEditorFacilityLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorFacilityDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorFacilityLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary,const FString& RewardRoot=TEXT(""));
 UDnd5eFacilityCatalogObject* GetCatalog() const { return Catalog; }
 UDnd5eRewardCatalogObject* GetRewardCatalog() const { return Rewards; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorFacilityLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eFacilityCatalogObject> Catalog;
 UPROPERTY(Transient) TObjectPtr<UDnd5eRewardCatalogObject> Rewards;
 FDnd5eEditorFacilityLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
