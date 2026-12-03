#include "Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
#include "Misc/Paths.h"

namespace
{
 FDnd5eJsonRuleDefinitionReadResult InvalidRequest()
 {
  FDnd5eJsonRuleDefinitionReadResult Result; Result.Status = EDnd5eJsonReadStatus::Failure;
  Dnd5eJsonLocalDocuments::LoadError(Result.Diagnostics, TEXT("Dnd5e.Rules.InvalidRequest"), TEXT("Supply a valid catalog and 1 to 1024 selected files."));
  return Result;
 }
}

FDnd5eJsonRuleDefinitionReadResult UDnd5eJsonRuleDefinitionLibrary::BuildCatalog(UDnd5eRuleDefinitionCatalogObject* Catalog, const TArray<FDnd5eJsonDocument>& Documents)
{
 if (!IsValid(Catalog)) { return InvalidRequest(); }
 auto Result = FDnd5eJsonRuleDefinitionReader::ReadDocuments(Documents);
 if (Result.Status != EDnd5eJsonReadStatus::Success) { return Result; }
 TArray<FDnd5eDiagnostic> Issues;
 if (!Catalog->ReplaceDefinitions(Result.Definitions, Issues))
 { Result.Diagnostics.Append(Issues); Result.Status = EDnd5eJsonReadStatus::Failure; Result.Definitions.Reset(); Result.AttachedSupplements = 0; Result.UnmatchedSupplements = 0; }
 return Result;
}

FDnd5eJsonRuleDefinitionReadResult UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(UDnd5eRuleDefinitionCatalogObject* Catalog, const FDnd5eJsonRuleDefinitionLoadRequest& Request)
{
 using namespace Dnd5eJsonLocalDocuments;
 if (!IsValid(Catalog) || Request.Files.IsEmpty() || Request.Files.Num() > 1024) { return InvalidRequest(); }
 FDnd5eJsonRuleDefinitionReadResult Failure; Failure.Status = EDnd5eJsonReadStatus::Failure;
 FString Root; TArray<FString> Paths;
 if (!ResolveDatasetRoot(Request.DatasetRoot, Request.DatasetNamespace, Root, Failure.Diagnostics)) { return Failure; }
 for (const auto& Relative : Request.Files)
 {
  FString Path;
  if (!ResolveSelectedFile(Root, Relative, Request.DatasetNamespace, Path, Failure.Diagnostics)) { return Failure; }
  if (Paths.ContainsByPredicate([&Path](const FString& Other) { return FPaths::IsSamePath(Other, Path); }))
  { LoadError(Failure.Diagnostics, TEXT("Dnd5e.Rules.DuplicateFile"), TEXT("Selected files must be unique."), Relative); return Failure; }
  Paths.Add(MoveTemp(Path));
 }
 TArray<FDnd5eJsonDocument> Documents; int64 TotalBytes = 0;
 for (int32 Index = 0; Index < Paths.Num(); ++Index)
 {
  FDnd5eJsonDocument Document;
  if (!ReadDocument(Paths[Index], Request.Files[Index], Request.DatasetNamespace, TotalBytes, Document, Failure.Diagnostics)) { return Failure; }
  Documents.Add(MoveTemp(Document));
 }
 return BuildCatalog(Catalog, Documents);
}
