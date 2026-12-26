#include "Subsystems/Encounter/Dnd5eEditorEncounterDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorEncounterLoadResult& UDnd5eEditorEncounterDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5eEncounterCatalogObject> Candidate(NewObject<UDnd5eEncounterCatalogObject>(this));
 auto Read=UDnd5eJsonEncounterLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorEncounterDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
