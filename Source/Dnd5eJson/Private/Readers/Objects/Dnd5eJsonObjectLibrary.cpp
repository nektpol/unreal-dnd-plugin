// Developed by Neko Creative Technologies
#include "Readers/Objects/Dnd5eJsonObjectLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonObjectReadResult UDnd5eJsonObjectLibrary::BuildCatalog(UDnd5eObjectCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonObjectReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Objects.InvalidCatalog"),TEXT("Supply a valid object catalog."));return R; }
 R=FDnd5eJsonObjectReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.SupplementsAttached=0;R.UnmatchedSupplements=0;R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonObjectReadResult UDnd5eJsonObjectLibrary::LoadCatalog(UDnd5eObjectCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonObjectReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Objects.InvalidCatalog"),TEXT("Supply a valid object catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 TArray<FString> Files={TEXT("objects.json")};
 if (bIncludeSupplementary) { Files.Add(TEXT("fluff-objects.json")); }
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
