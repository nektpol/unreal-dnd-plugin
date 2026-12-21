#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorVehicleLoadResult& UDnd5eEditorVehicleDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary)
{
 const TStrongObjectPtr<UDnd5eVehicleCatalogObject> Candidate(NewObject<UDnd5eVehicleCatalogObject>(this));
 auto Read=UDnd5eJsonVehicleLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorVehicleDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
