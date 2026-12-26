#include "Subsystems/Homecrafts/Dnd5eEditorHomecraftDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorHomecraftLoadResult& UDnd5eEditorHomecraftDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary)
{
 const TStrongObjectPtr<UDnd5eHomecraftCatalogObject> Candidate(NewObject<UDnd5eHomecraftCatalogObject>(this));
 auto Read=UDnd5eJsonHomecraftLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorHomecraftDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
