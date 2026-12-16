// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Rewards/Dnd5eJsonRewardLibrary.h"
#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Readers/Bastions/Dnd5eJsonFacilityLibrary.h"
#include "Dnd5eEditorRewardDatasetSubsystem.generated.h"

struct FDnd5eEditorRewardLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorRewardDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorRewardLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary,const FString& OptionRoot=TEXT(""),const FString& FacilityRoot=TEXT(""));
 UDnd5eRewardCatalogObject* GetCatalog() const { return Catalog; }
 UDnd5eOptionCatalogObject* GetOptionCatalog() const { return Options; }
 UDnd5eFacilityCatalogObject* GetFacilityCatalog() const { return Facilities; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorRewardLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eRewardCatalogObject> Catalog;
 UPROPERTY(Transient) TObjectPtr<UDnd5eOptionCatalogObject> Options;
 UPROPERTY(Transient) TObjectPtr<UDnd5eFacilityCatalogObject> Facilities;
 FDnd5eEditorRewardLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
