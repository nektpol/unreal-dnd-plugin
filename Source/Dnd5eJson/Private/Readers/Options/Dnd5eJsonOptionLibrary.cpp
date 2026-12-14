#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
#include "Misc/Paths.h"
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
 // Keep the original file pair atomic. A creation-only root can also be loaded independently.
 const bool bCreation=FPaths::FileExists(FPaths::Combine(Root,TEXT("charcreationoptions.json")));
 const bool bFeatFiles=FPaths::FileExists(FPaths::Combine(Root,TEXT("feats.json")))||
  FPaths::FileExists(FPaths::Combine(Root,TEXT("optionalfeatures.json")));
 TArray<FString> Files;
 if (bFeatFiles||!bCreation)
 {
  Files.Add(TEXT("feats.json"));
  Files.Add(TEXT("optionalfeatures.json"));
 }
 if (bCreation) { Files.Add(TEXT("charcreationoptions.json")); }
 if (bIncludeSupplementary)
 {
  const int32 Count=Files.Num();
  for (int32 I=0;I<Count;++I) { Files.Add(TEXT("fluff-")+Files[I]); }
 }
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
