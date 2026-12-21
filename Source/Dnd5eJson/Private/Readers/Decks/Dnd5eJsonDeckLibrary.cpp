// Developed by Neko Creative Technologies
#include "Readers/Decks/Dnd5eJsonDeckLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonDeckReadResult UDnd5eJsonDeckLibrary::BuildCatalog(UDnd5eDeckCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonDeckReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Decks.InvalidCatalog"),TEXT("Supply a valid deck catalog."));return R; }
 R=FDnd5eJsonDeckReader::ReadDocuments(Documents);if (R.Status==EDnd5eJsonReadStatus::Success)
 { TArray<FDnd5eDiagnostic> Issues;if (!Catalog->ReplaceRecords(R.Records,Issues)) { R.Status=EDnd5eJsonReadStatus::Failure;R.Records.Reset();R.Diagnostics.Append(Issues); } }return R;
}
FDnd5eJsonDeckReadResult UDnd5eJsonDeckLibrary::LoadCatalog(UDnd5eDeckCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;FDnd5eJsonDeckReadResult R;R.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(R.Diagnostics,TEXT("Dnd5e.Decks.InvalidCatalog"),TEXT("Supply a valid deck catalog."));return R; }
 FString Root,Path;FDnd5eJsonDocument Document;int64 Total=0;
 if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,R.Diagnostics)||
     !ResolveSelectedFile(Root,TEXT("decks.json"),DatasetNamespace,Path,R.Diagnostics)||
     !ReadDocument(Path,TEXT("decks.json"),DatasetNamespace,Total,Document,R.Diagnostics)) { return R; }
 return BuildCatalog(Catalog,{MoveTemp(Document)});
}
