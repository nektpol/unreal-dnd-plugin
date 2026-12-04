#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Misc/Paths.h"

FDnd5eJsonClassReadResult UDnd5eJsonClassLibrary::BuildCatalog(UDnd5eClassCatalogObject* Catalog,const TArray<FDnd5eJsonDocument>& Documents)
{
 if (!IsValid(Catalog))
 {
  FDnd5eJsonClassReadResult R; R.Status=EDnd5eJsonReadStatus::Failure;
  Dnd5eJsonLocalDocuments::LoadError(R.Diagnostics,TEXT("Dnd5e.Classes.InvalidCatalog"),TEXT("Supply a valid class catalog object.")); return R;
 }
 auto Result=FDnd5eJsonClassReader::ReadDocuments(Documents);
 if (Result.Status==EDnd5eJsonReadStatus::Success)
 {
  TArray<FDnd5eDiagnostic> Issues;
  if (!Catalog->ReplaceRecords(Result.Records,Issues)) { Result.Status=EDnd5eJsonReadStatus::Failure; Result.Records.Reset(); Result.CopiesResolved=0; Result.SupplementsAttached=0; Result.UnmatchedSupplements=0; Result.Diagnostics.Append(Issues); }
 }
 return Result;
}
FDnd5eJsonClassReadResult UDnd5eJsonClassLibrary::LoadCatalog(UDnd5eClassCatalogObject* Catalog,const FString& DatasetRoot,const FString& DatasetNamespace,bool bIncludeSupplementary)
{
 using namespace Dnd5eJsonReader; using namespace Dnd5eJsonLocalDocuments;
 FDnd5eJsonClassReadResult Failure; Failure.Status=EDnd5eJsonReadStatus::Failure;
 if (!IsValid(Catalog)) { LoadError(Failure.Diagnostics,TEXT("Dnd5e.Classes.InvalidCatalog"),TEXT("Supply a valid class catalog object.")); return Failure; }
 FString Root; if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,Failure.Diagnostics)) { return Failure; }
 TArray<FDnd5eJsonDocument> Documents; TArray<FString> Paths; int64 TotalBytes=0;
 for (const TCHAR* IndexName:{TEXT("index.json"),TEXT("fluff-index.json")})
 {
  if (!bIncludeSupplementary && FCString::Strcmp(IndexName,TEXT("fluff-index.json"))==0) { continue; }
  FString Path; FDnd5eJsonDocument Index;
  if (!ResolveSelectedFile(Root,IndexName,DatasetNamespace,Path,Failure.Diagnostics)||!ReadDocument(Path,IndexName,DatasetNamespace,TotalBytes,Index,Failure.Diagnostics)) { return Failure; }
  FReadState State{Index.Context,Index.JsonText,Failure.Diagnostics,FString{}}; TSharedPtr<FJsonValue> Value; TSharedPtr<FJsonObject> Object;
  if (!ValidateReadContext(State)||!ValidateDocumentText(State)||!PreflightJson(State)||!ParseJsonDocument(Value,State)||!RequireObject(Value,TEXT(""),Object,State)) { return Failure; }
  TArray<FString> Keys; for (const auto& Pair:Object->Values) { Keys.Emplace(Pair.Key.Len(),*Pair.Key); } Keys.Sort();
  if (Keys.Num()>1024 || Paths.Num()+Keys.Num()>1024) { LoadError(Failure.Diagnostics,TEXT("Dnd5e.Classes.ResourceLimit"),TEXT("Too many selected class files.")); return Failure; }
  for (const auto& Key:Keys)
  {
   FString Relative; if (!ReadRequiredString(*Object,*Key,TEXT(""),Relative,State)) { return Failure; }
   FString Full; if (!ResolveSelectedFile(Root,Relative,DatasetNamespace,Full,Failure.Diagnostics)) { return Failure; }
   if (Paths.ContainsByPredicate([&Full](const FString& Other){return FPaths::IsSamePath(Other,Full);})) { LoadError(Failure.Diagnostics,TEXT("Dnd5e.Classes.DuplicateFile"),TEXT("Class index files must select unique documents.")); return Failure; }
   Paths.Add(Full); FDnd5eJsonDocument Document;
   if (!ReadDocument(Full,Relative,DatasetNamespace,TotalBytes,Document,Failure.Diagnostics)) { return Failure; } Documents.Add(MoveTemp(Document));
  }
 }
 return BuildCatalog(Catalog,Documents);
}
