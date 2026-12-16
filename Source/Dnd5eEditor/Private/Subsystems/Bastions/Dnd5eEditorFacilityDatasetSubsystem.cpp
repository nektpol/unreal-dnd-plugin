#include "Subsystems/Bastions/Dnd5eEditorFacilityDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorFacilityLoadResult& UDnd5eEditorFacilityDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary,const FString& RewardRoot)
{
 const TStrongObjectPtr<UDnd5eFacilityCatalogObject> Candidate(NewObject<UDnd5eFacilityCatalogObject>(this));
 auto Read=UDnd5eJsonFacilityLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 TStrongObjectPtr<UDnd5eRewardCatalogObject> RewardCandidate;
 if (Read.Status==EDnd5eJsonReadStatus::Success&&!RewardRoot.IsEmpty())
 {
  RewardCandidate.Reset(NewObject<UDnd5eRewardCatalogObject>(this));auto RewardRead=UDnd5eJsonRewardLibrary::LoadCatalog(RewardCandidate.Get(),RewardRoot,Namespace,bIncludeSupplementary);
  LastLoadResult.Diagnostics.Append(RewardRead.Diagnostics);LastLoadResult.Status=RewardRead.Status;
 }
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();Rewards=RewardCandidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorFacilityDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;Rewards=nullptr;LastLoadResult={};Super::Deinitialize(); }
