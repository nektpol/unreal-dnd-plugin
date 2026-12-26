#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorTableLoadResult& UDnd5eEditorTableDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeGenerated)
{
 const TStrongObjectPtr<UDnd5eTableCatalogObject> Candidate(NewObject<UDnd5eTableCatalogObject>(this));
 auto Read=UDnd5eJsonTableLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeGenerated);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorTableDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
