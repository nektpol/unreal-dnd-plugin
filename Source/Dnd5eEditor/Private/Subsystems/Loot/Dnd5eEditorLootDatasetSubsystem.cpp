#include "Subsystems/Loot/Dnd5eEditorLootDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorLootLoadResult& UDnd5eEditorLootDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5eLootCatalogObject> Candidate(NewObject<UDnd5eLootCatalogObject>(this));
 auto Read=UDnd5eJsonLootLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorLootDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
