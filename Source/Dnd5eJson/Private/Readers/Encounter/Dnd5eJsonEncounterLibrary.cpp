// Developed by Neko Creative Technologies
#include "Readers/Encounter/Dnd5eJsonEncounterLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonEncounterReadResult UDnd5eJsonEncounterLibrary::BuildCatalog(UDnd5eEncounterCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonEncounterReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Encounter.InvalidCatalog"),TEXT("Supply a valid encounter catalog."));return R; }
 R=FDnd5eJsonEncounterReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonEncounterReadResult UDnd5eJsonEncounterLibrary::LoadCatalog(UDnd5eEncounterCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonEncounterReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Encounter.InvalidCatalog"),TEXT("Supply a valid encounter catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 TArray<FString> Files={TEXT("encounters.json")};
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
