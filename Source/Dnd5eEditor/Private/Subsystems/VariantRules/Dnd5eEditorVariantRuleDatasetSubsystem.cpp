// Developed by Neko Creative Technologies
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eTags.h"

const FDnd5eEditorVariantRuleLoadResult& UDnd5eEditorVariantRuleDatasetSubsystem::LoadSelection(const FString& Root,const FString& Namespace,bool bLoadHazards,bool bLoadSharedRules,bool bIncludeSharedRuleSupplementary)
{
 TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Candidate(NewObject<UDnd5eRuleDefinitionCatalogObject>(this));
 FDnd5eJsonRuleDefinitionLoadRequest Request;
 Request.DatasetRoot=Root;Request.DatasetNamespace=Namespace;Request.Files={TEXT("variantrules.json")};
 auto Read=UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Candidate.Get(),Request);
 LastLoadResult={};LastLoadResult.Status=Read.Status;LastLoadResult.Diagnostics=MoveTemp(Read.Diagnostics);
 if (Read.Status!=EDnd5eJsonReadStatus::Success) { return LastLoadResult; }
 if (Read.Definitions.IsEmpty()||Read.Definitions.ContainsByPredicate([](const auto& R){return R.Header.RecordId.Category!=Dnd5e::Category::Rule;}))
 {
  auto& D=LastLoadResult.Diagnostics.AddDefaulted_GetRef();D.Code=TEXT("Dnd5e.VariantRules.InvalidSelection");D.Severity=EDnd5eDiagnosticSeverity::Error;
  D.RelativeFilePath=TEXT("variantrules.json");D.Message=TEXT("Select a file containing variant rule definitions only.");
  LastLoadResult.Status=EDnd5eJsonReadStatus::Failure;return LastLoadResult;
 }
 if (bLoadSharedRules)
 {
  TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Shared(NewObject<UDnd5eRuleDefinitionCatalogObject>(this));
  FDnd5eJsonRuleDefinitionLoadRequest SharedRequest;
  SharedRequest.DatasetRoot=Root;SharedRequest.DatasetNamespace=Namespace;
  if (bIncludeSharedRuleSupplementary)
  {
   SharedRequest.Files.Add(TEXT("fluff-conditionsdiseases.json"));
   SharedRequest.Files.Add(TEXT("fluff-languages.json"));
  }
  auto SharedRead=UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Shared.Get(),SharedRequest);
  LastLoadResult.Diagnostics.Append(MoveTemp(SharedRead.Diagnostics));
  LastLoadResult.Status=SharedRead.Status;
  if (SharedRead.Status!=EDnd5eJsonReadStatus::Success) { return LastLoadResult; }
  Read.Definitions.Append(MoveTemp(SharedRead.Definitions));
  TArray<FDnd5eDiagnostic> Issues;
  if (!Candidate->ReplaceDefinitions(Read.Definitions,Issues))
  {
   LastLoadResult.Diagnostics.Append(MoveTemp(Issues));
   LastLoadResult.Status=EDnd5eJsonReadStatus::Failure;
   return LastLoadResult;
  }
 }
 TStrongObjectPtr<UDnd5eTrapHazardCatalogObject> Related;
 if (bLoadHazards)
 {
  Related.Reset(NewObject<UDnd5eTrapHazardCatalogObject>(this));
  auto Extra=UDnd5eJsonTrapHazardLibrary::LoadCatalog(Related.Get(),Root,Namespace,false);
  LastLoadResult.Diagnostics.Append(MoveTemp(Extra.Diagnostics));LastLoadResult.Status=Extra.Status;
  if (Extra.Status!=EDnd5eJsonReadStatus::Success) { return LastLoadResult; }
 }
 Catalog=Candidate.Get();Hazards=Related.Get();LastLoadResult.RecordCount=Catalog->GetDefinitionCount();
 CatalogChanged.Broadcast();return LastLoadResult;
}

void UDnd5eEditorVariantRuleDatasetSubsystem::Deinitialize()
{ CatalogChanged.Clear();Catalog=nullptr;Hazards=nullptr;LastLoadResult={};Super::Deinitialize(); }
