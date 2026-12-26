#include "Subsystems/Volume/Dnd5eEditorVolumeDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorVolumeLoadResult& UDnd5eEditorVolumeDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5eVolumeCatalogObject> Candidate(NewObject<UDnd5eVolumeCatalogObject>(this));
 auto Read=UDnd5eJsonVolumeLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorVolumeDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
