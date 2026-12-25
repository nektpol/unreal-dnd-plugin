// Developed by Neko Creative Technologies
#include "Readers/Deities/Dnd5eJsonDeityLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonDeityReadResult UDnd5eJsonDeityLibrary::BuildCatalog(UDnd5eDeityCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonDeityReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Deities.InvalidCatalog"),TEXT("Supply a valid deity catalog."));return R; }
 R=FDnd5eJsonDeityReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonDeityReadResult UDnd5eJsonDeityLibrary::LoadCatalog(UDnd5eDeityCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonDeityReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Deities.InvalidCatalog"),TEXT("Supply a valid deity catalog."));return R; }
 FString Root,Path;FDnd5eJsonDocument Document;int64 Total=0;
 if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)||
     !ResolveSelectedFile(Root,TEXT("deities.json"),DatasetNamespace,Path,R.Diagnostics)||
     !ReadDocument(Path,TEXT("deities.json"),DatasetNamespace,Total,Document,R.Diagnostics)) { return R; }
 return BuildCatalog(Catalog,{MoveTemp(Document)});
}
