#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorClassLoadResult& UDnd5eEditorClassDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary,const FString& OptionRoot)
{
 const TStrongObjectPtr<UDnd5eClassCatalogObject> Candidate(NewObject<UDnd5eClassCatalogObject>(this));
 auto Read=UDnd5eJsonClassLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 TStrongObjectPtr<UDnd5eOptionCatalogObject> OptionCandidate;
 if (Read.Status==EDnd5eJsonReadStatus::Success&&!OptionRoot.IsEmpty())
 {
  OptionCandidate.Reset(NewObject<UDnd5eOptionCatalogObject>(this));auto OptionRead=UDnd5eJsonOptionLibrary::LoadCatalog(OptionCandidate.Get(),OptionRoot,Namespace,bIncludeSupplementary);
  LastLoadResult.Diagnostics.Append(OptionRead.Diagnostics);LastLoadResult.Status=OptionRead.Status;
 }
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();Options=OptionCandidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorClassDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;Options=nullptr;LastLoadResult={};Super::Deinitialize(); }
