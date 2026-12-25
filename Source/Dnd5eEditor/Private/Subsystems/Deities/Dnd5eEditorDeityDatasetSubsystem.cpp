#include "Subsystems/Deities/Dnd5eEditorDeityDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorDeityLoadResult& UDnd5eEditorDeityDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,const FString& RewardRoot)
{
 const TStrongObjectPtr<UDnd5eDeityCatalogObject> Candidate(NewObject<UDnd5eDeityCatalogObject>(this));
 auto Read=UDnd5eJsonDeityLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 TStrongObjectPtr<UDnd5eRewardCatalogObject> RewardCandidate;
 if (Read.Status==EDnd5eJsonReadStatus::Success&&!RewardRoot.IsEmpty())
 {
  RewardCandidate.Reset(NewObject<UDnd5eRewardCatalogObject>(this));auto RewardRead=UDnd5eJsonRewardLibrary::LoadCatalog(RewardCandidate.Get(),RewardRoot,Namespace,false);
  LastLoadResult.Diagnostics.Append(RewardRead.Diagnostics);LastLoadResult.Status=RewardRead.Status;
 }
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();Rewards=RewardCandidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorDeityDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;Rewards=nullptr;LastLoadResult={};Super::Deinitialize(); }
