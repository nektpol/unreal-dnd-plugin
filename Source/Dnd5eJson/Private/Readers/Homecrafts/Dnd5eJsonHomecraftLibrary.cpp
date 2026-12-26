// Developed by Neko Creative Technologies
#include "Readers/Homecrafts/Dnd5eJsonHomecraftLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonHomecraftReadResult UDnd5eJsonHomecraftLibrary::BuildCatalog(UDnd5eHomecraftCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonHomecraftReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Homecrafts.InvalidCatalog"),TEXT("Supply a valid homecraft catalog."));return R; }
 R=FDnd5eJsonHomecraftReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.SupplementsAttached=0;R.UnmatchedSupplements=0;R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonHomecraftReadResult UDnd5eJsonHomecraftLibrary::LoadCatalog(UDnd5eHomecraftCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonHomecraftReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Homecrafts.InvalidCatalog"),TEXT("Supply a valid homecraft catalog."));return R; }
 FString Root;if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)) { return R; }TArray<FDnd5eJsonDocument> Documents;int64 Total=0;
 TArray<FString> Files={TEXT("homecrafts.json")};
 if (bIncludeSupplementary) { Files.Add(TEXT("fluff-homecrafts.json")); }
 for (const FString& File:Files)
 {
  FString Path;FDnd5eJsonDocument D;
  if (!ResolveSelectedFile(Root,File,DatasetNamespace,Path,R.Diagnostics)||!ReadDocument(Path,File,DatasetNamespace,Total,D,R.Diagnostics)) { return R; }
  Documents.Add(MoveTemp(D));
 }
 return BuildCatalog(Catalog,Documents);
}
