#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorDeckLoadResult& UDnd5eEditorDeckDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5eDeckCatalogObject> Candidate(NewObject<UDnd5eDeckCatalogObject>(this));
 auto Read=UDnd5eJsonDeckLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorDeckDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
