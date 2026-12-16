// Developed by Neko Creative Technologies
#include "Readers/Bastions/Dnd5eJsonFacilityLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonFacilityReadResult UDnd5eJsonFacilityLibrary::BuildCatalog(UDnd5eFacilityCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonFacilityReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Bastions.InvalidCatalog"),TEXT("Supply a valid facility catalog."));return R; }
 R=FDnd5eJsonFacilityReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.SupplementsAttached=0;R.UnmatchedSupplements=0;R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonFacilityReadResult UDnd5eJsonFacilityLibrary::LoadCatalog(UDnd5eFacilityCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonFacilityReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Bastions.InvalidCatalog"),TEXT("Supply a valid facility catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 TArray<FString> Files={TEXT("bastions.json")};
 if (bIncludeSupplementary) { Files.Add(TEXT("fluff-bastions.json")); }
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
