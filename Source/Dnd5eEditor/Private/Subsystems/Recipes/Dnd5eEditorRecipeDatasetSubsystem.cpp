#include "Subsystems/Recipes/Dnd5eEditorRecipeDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
const FDnd5eEditorRecipeLoadResult& UDnd5eEditorRecipeDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary)
{
 const TStrongObjectPtr<UDnd5eRecipeCatalogObject> Candidate(NewObject<UDnd5eRecipeCatalogObject>(this));
 auto Read=UDnd5eJsonRecipeLibrary::LoadCatalog(Candidate.Get(),Root,Namespace,bIncludeSupplementary);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (LastLoadResult.Status==EDnd5eJsonReadStatus::Success)
 { Catalog=Candidate.Get();LastLoadResult.RecordCount=Catalog->GetRecordCount();CatalogChanged.Broadcast(); }
 return LastLoadResult;
}
void UDnd5eEditorRecipeDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;LastLoadResult={};Super::Deinitialize(); }
