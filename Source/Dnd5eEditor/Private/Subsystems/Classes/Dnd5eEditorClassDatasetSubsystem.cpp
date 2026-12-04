// Developed by Neko Creative Technologies
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"

const FDnd5eEditorClassLoadResult& UDnd5eEditorClassDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary)
{
 auto* Candidate=Catalog.Get();if (!Candidate) { Candidate=NewObject<UDnd5eClassCatalogObject>(this); }
 auto Read=UDnd5eJsonClassLibrary::LoadCatalog(Candidate,Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (Read.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate;LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorClassDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
