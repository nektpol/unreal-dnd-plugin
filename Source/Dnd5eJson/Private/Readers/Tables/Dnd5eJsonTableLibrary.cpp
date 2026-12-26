// Developed by Neko Creative Technologies
#include "Readers/Tables/Dnd5eJsonTableLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonTableReadResult UDnd5eJsonTableLibrary::BuildCatalog(UDnd5eTableCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonTableReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Tables.InvalidCatalog"),TEXT("Supply a valid table catalog."));return R; }
 R=FDnd5eJsonTableReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonTableReadResult UDnd5eJsonTableLibrary::LoadCatalog(UDnd5eTableCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeGenerated)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonTableReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Tables.InvalidCatalog"),TEXT("Supply a valid table catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 TArray<FString> Files={TEXT("tables.json")};
 if (bIncludeGenerated) { Files.Add(TEXT("generated/gendata-tables.json")); }
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
