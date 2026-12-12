#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
FDnd5eJsonOptionReadResult UDnd5eJsonOptionLibrary::BuildCatalog(UDnd5eOptionCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonOptionReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Options.InvalidCatalog"),TEXT("Supply a valid option catalog."));return R; }
 R=FDnd5eJsonOptionReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.VersionsGenerated=0;R.CopiesResolved=0;R.SupplementsAttached=0;R.UnmatchedSupplements=0;R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonOptionReadResult UDnd5eJsonOptionLibrary::LoadCatalog(UDnd5eOptionCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonOptionReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Options.InvalidCatalog"),TEXT("Supply a valid option catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 for (const TCHAR* File:{TEXT("feats.json"),TEXT("optionalfeatures.json"),TEXT("fluff-feats.json"),TEXT("fluff-optionalfeatures.json")})
 {
  if (!bIncludeSupplementary&&FString(File).StartsWith(TEXT("fluff-"))) { continue; }FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }Documents.Add(MoveTemp(D));
 }return BuildCatalog(Catalog,Documents);
}
