#include "Subsystems/Objects/Dnd5eEditorObjectDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorObjectLoadResult& UDnd5eEditorObjectDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary)
{
 const TStrongObjectPtr<UDnd5eObjectCatalogObject> Candidate(NewObject<UDnd5eObjectCatalogObject>(this));
 auto Read=UDnd5eJsonObjectLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorObjectDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
