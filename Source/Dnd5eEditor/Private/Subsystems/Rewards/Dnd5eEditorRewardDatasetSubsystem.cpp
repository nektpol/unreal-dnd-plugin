#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorRewardLoadResult& UDnd5eEditorRewardDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary,const FString& OptionRoot,const FString& FacilityRoot)
{
 const TStrongObjectPtr<UDnd5eRewardCatalogObject> Candidate(NewObject<UDnd5eRewardCatalogObject>(this));
 auto Read=UDnd5eJsonRewardLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 TStrongObjectPtr<UDnd5eOptionCatalogObject> OptionCandidate;
 if (Read.Status==EDnd5eJsonReadStatus::Success&&!OptionRoot.IsEmpty())
 {
  OptionCandidate.Reset(NewObject<UDnd5eOptionCatalogObject>(this));auto OptionRead=UDnd5eJsonOptionLibrary::LoadCatalog(OptionCandidate.Get(),OptionRoot,Namespace,bIncludeSupplementary);
  LastLoadResult.Diagnostics.Append(OptionRead.Diagnostics);LastLoadResult.Status=OptionRead.Status;
 }
 TStrongObjectPtr<UDnd5eFacilityCatalogObject> FacilityCandidate;
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success&&!FacilityRoot.IsEmpty())
 {
  FacilityCandidate.Reset(NewObject<UDnd5eFacilityCatalogObject>(this));
  auto FacilityRead=UDnd5eJsonFacilityLibrary::LoadCatalog(FacilityCandidate.Get(),FacilityRoot,Namespace,bIncludeSupplementary);
  LastLoadResult.Diagnostics.Append(FacilityRead.Diagnostics);LastLoadResult.Status=FacilityRead.Status;
 }
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();Options=OptionCandidate.Get();Facilities=FacilityCandidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorRewardDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;Options=nullptr;Facilities=nullptr;LastLoadResult={};Super::Deinitialize(); }
