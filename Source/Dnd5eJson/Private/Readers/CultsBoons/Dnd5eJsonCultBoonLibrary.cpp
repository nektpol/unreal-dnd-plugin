// Developed by Neko Creative Technologies
#include "Readers/CultsBoons/Dnd5eJsonCultBoonLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonCultBoonReadResult UDnd5eJsonCultBoonLibrary::BuildCatalog(UDnd5eCultBoonCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonCultBoonReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.CultsBoons.InvalidCatalog"),TEXT("Supply a valid cult and boon catalog."));return R; }
 R=FDnd5eJsonCultBoonReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonCultBoonReadResult UDnd5eJsonCultBoonLibrary::LoadCatalog(UDnd5eCultBoonCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonCultBoonReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.CultsBoons.InvalidCatalog"),TEXT("Supply a valid cult and boon catalog."));return R; }
 FString Root,Path;FDnd5eJsonDocument Document;int64 Total=0;
 if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)||
     !ResolveSelectedFile(Root,TEXT("cultsboons.json"),DatasetNamespace,Path,R.Diagnostics)||
     !ReadDocument(Path,TEXT("cultsboons.json"),DatasetNamespace,Total,Document,R.Diagnostics)) { return R; }
 return BuildCatalog(Catalog,{MoveTemp(Document)});
}
