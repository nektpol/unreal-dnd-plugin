// Developed by Neko Creative Technologies
#include "Readers/Psionics/Dnd5eJsonPsionicLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"

FDnd5eJsonPsionicReadResult UDnd5eJsonPsionicLibrary::BuildCatalog(UDnd5ePsionicCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 FDnd5eJsonPsionicReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog))
 {
  Dnd5eJsonLocalDocuments::LoadError(Result.Diagnostics,TEXT("Dnd5e.Psionics.InvalidCatalog"),TEXT("Supply a valid psionic catalog."));
  return Result;
 }
 Result=FDnd5eJsonPsionicReader::ReadDocuments(Documents);
 TArray<FDnd5eDiagnostic> Issues;
 if (Result.Status==EDnd5eJsonReadStatus::Success&&!Catalog->ReplaceRecords(Result.Records,Issues))
 {
  Result.Status=EDnd5eJsonReadStatus::Failure;Result.Records.Reset();Result.Diagnostics.Append(Issues);
 }
 return Result;
}

FDnd5eJsonPsionicReadResult UDnd5eJsonPsionicLibrary::LoadCatalog(UDnd5ePsionicCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;
 FDnd5eJsonPsionicReadResult Result;Result.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(Result.Diagnostics,TEXT("Dnd5e.Psionics.InvalidCatalog"),TEXT("Supply a valid psionic catalog."));return Result; }
 const FString File=TEXT("psionics.json");
 FString Root,Path;int64 Total=0;FDnd5eJsonDocument Document;
 if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,Result.Diagnostics)||
     !ResolveSelectedFile(Root,File,DatasetNamespace,Path,Result.Diagnostics)||
     !ReadDocument(Path,File,DatasetNamespace,Total,Document,Result.Diagnostics)) { return Result; }
 return BuildCatalog(Catalog,{MoveTemp(Document)});
}
