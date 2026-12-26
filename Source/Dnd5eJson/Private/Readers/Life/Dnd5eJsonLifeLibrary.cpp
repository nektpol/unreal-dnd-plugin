// Developed by Neko Creative Technologies
#include "Readers/Life/Dnd5eJsonLifeLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonLifeReadResult UDnd5eJsonLifeLibrary::BuildCatalog(UDnd5eLifeCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonLifeReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Life.InvalidCatalog"),TEXT("Supply a valid life catalog."));return R; }
 R=FDnd5eJsonLifeReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonLifeReadResult UDnd5eJsonLifeLibrary::LoadCatalog(UDnd5eLifeCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonLifeReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Life.InvalidCatalog"),TEXT("Supply a valid life catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 TArray<FString> Files={TEXT("names.json"),TEXT("life.json")};
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
