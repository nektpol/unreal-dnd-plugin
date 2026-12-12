#include "Readers/Origins/Dnd5eJsonOriginLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
FDnd5eJsonOriginReadResult UDnd5eJsonOriginLibrary::BuildCatalog(UDnd5eOriginCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonOriginReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Origins.InvalidCatalog"),TEXT("Supply a valid origin catalog."));return R; }
 R=FDnd5eJsonOriginReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.VersionsGenerated=0;R.CopiesResolved=0;R.SupplementsAttached=0;R.UnmatchedSupplements=0;R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonOriginReadResult UDnd5eJsonOriginLibrary::LoadCatalog(UDnd5eOriginCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonOriginReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Origins.InvalidCatalog"),TEXT("Supply a valid origin catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 for (const TCHAR* File:{TEXT("races.json"),TEXT("backgrounds.json"),TEXT("fluff-races.json"),TEXT("fluff-backgrounds.json")})
 {
  if (!bIncludeSupplementary&&FString(File).StartsWith(TEXT("fluff-"))) { continue; }FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }Documents.Add(MoveTemp(D));
 }return BuildCatalog(Catalog,Documents);
}
