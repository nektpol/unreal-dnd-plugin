#include "Subsystems/CultsBoons/Dnd5eEditorCultBoonDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorCultBoonLoadResult& UDnd5eEditorCultBoonDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5eCultBoonCatalogObject> Candidate(NewObject<UDnd5eCultBoonCatalogObject>(this));
 auto Read=UDnd5eJsonCultBoonLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorCultBoonDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
