#include "Catalog/Rules/Dnd5eRuleDefinitionCatalogObject.h"
bool UDnd5eRuleDefinitionCatalogObject::ReplaceDefinitions(const TArray<FDnd5eRuleDefinition>& Definitions, TArray<FDnd5eDiagnostic>& Diagnostics) { return Catalog.ReplaceDefinitions(Definitions, Diagnostics); }
bool UDnd5eRuleDefinitionCatalogObject::TryGetDefinition(const FDnd5eRecordId& Id, FDnd5eRuleDefinition& Out) const { return Catalog.TryGetDefinition(Id, Out); }
int32 UDnd5eRuleDefinitionCatalogObject::GetDefinitionCount() const { return Catalog.GetDefinitionCount(); }
TArray<FDnd5eRecordId> UDnd5eRuleDefinitionCatalogObject::QueryIds(const FString& DatasetNamespace, FGameplayTag Category, const FString& SourceId, const FString& Name) const { return Catalog.QueryIds(DatasetNamespace, Category, SourceId, Name); }
EDnd5eRuleDefinitionMatchStatus UDnd5eRuleDefinitionCatalogObject::MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(DatasetNamespace, Selector, Candidates); }
EDnd5eRuleDefinitionMatchStatus UDnd5eRuleDefinitionCatalogObject::ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference, FDnd5eRuleDefinition& Out, TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(DatasetNamespace, Reference, Out, Candidates); }

TArray<FDnd5eRecordId> UDnd5eRuleDefinitionCatalogObject::FindPriorPrintings(const FDnd5eRecordId& Id) const
{ return Catalog.FindPriorPrintings(Id); }
