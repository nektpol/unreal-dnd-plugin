#include "Catalog/Classes/Dnd5eClassCatalogObject.h"
bool UDnd5eClassCatalogObject::ReplaceRecords(const TArray<FDnd5eClassRecord>& Records, TArray<FDnd5eDiagnostic>& Diagnostics) { return Catalog.ReplaceRecords(Records, Diagnostics); }
bool UDnd5eClassCatalogObject::TryGetRecord(const FDnd5eRecordId& Id, FDnd5eClassRecord& Out) const { return Catalog.TryGetRecord(Id, Out); }
int32 UDnd5eClassCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
TArray<FDnd5eRecordId> UDnd5eClassCatalogObject::QueryIds(const FString& DatasetNamespace, FGameplayTag Category) const { return Catalog.QueryIds(DatasetNamespace, Category); }
EDnd5eClassMatchStatus UDnd5eClassCatalogObject::MatchSelector(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(DatasetNamespace, Selector, Candidates); }
EDnd5eClassMatchStatus UDnd5eClassCatalogObject::ResolveReference(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference, bool bApplyFeatureUidDefaults, FDnd5eClassRecord& Out, TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(DatasetNamespace, Reference, bApplyFeatureUidDefaults, Out, Candidates); }
