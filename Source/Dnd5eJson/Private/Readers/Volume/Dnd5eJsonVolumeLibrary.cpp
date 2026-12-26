// Developed by Neko Creative Technologies
#include "Readers/Volume/Dnd5eJsonVolumeLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonVolumeReadResult UDnd5eJsonVolumeLibrary::BuildCatalog(UDnd5eVolumeCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonVolumeReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Volume.InvalidCatalog"),TEXT("Supply a valid volume catalog."));return R; }
 R=FDnd5eJsonVolumeReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonVolumeReadResult UDnd5eJsonVolumeLibrary::LoadCatalog(UDnd5eVolumeCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 FDnd5eJsonVolumeReadResult Read;
 Read.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog))
 {
  Dnd5eJsonLocalDocuments::LoadError(Read.Diagnostics,TEXT("Dnd5e.Volume.InvalidCatalog"),TEXT("Supply a valid volume catalog."));
  return Read;
 }
 Read=FDnd5eJsonVolumeReader::ReadDirectory(DatasetRoot,DatasetNamespace);
 if (Read.Status==EDnd5eJsonReadStatus::Success)
 {
  TArray<FDnd5eDiagnostic> Issues;
  if (!Catalog->ReplaceRecords(Read.Records,Issues))
  {
   Read.Status=EDnd5eJsonReadStatus::Failure;
   Read.Records.Reset();
   Read.Diagnostics.Append(Issues);
  }
 }
 return Read;
}
