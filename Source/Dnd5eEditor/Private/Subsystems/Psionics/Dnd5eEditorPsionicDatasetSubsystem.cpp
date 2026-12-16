#include "Subsystems/Psionics/Dnd5eEditorPsionicDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorPsionicLoadResult& UDnd5eEditorPsionicDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5ePsionicCatalogObject> Candidate(NewObject<UDnd5ePsionicCatalogObject>(this));
 auto Read=UDnd5eJsonPsionicLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);

 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorPsionicDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
