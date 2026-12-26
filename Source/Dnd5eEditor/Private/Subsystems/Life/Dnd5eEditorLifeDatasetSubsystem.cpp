#include "Subsystems/Life/Dnd5eEditorLifeDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorLifeLoadResult& UDnd5eEditorLifeDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace)
{
 const TStrongObjectPtr<UDnd5eLifeCatalogObject> Candidate(NewObject<UDnd5eLifeCatalogObject>(this));
 auto Read=UDnd5eJsonLifeLibrary::LoadCatalog(Candidate.Get(),Root,Namespace);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorLifeDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
