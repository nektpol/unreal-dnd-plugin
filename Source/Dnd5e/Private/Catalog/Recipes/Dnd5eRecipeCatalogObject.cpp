#include "Catalog/Recipes/Dnd5eRecipeCatalogObject.h"
bool UDnd5eRecipeCatalogObject::ReplaceRecords(const TArray<FDnd5eRecipeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eRecipeCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eRecipeRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eRecipeCatalogObject::QueryIds(const FString& Namespace,EDnd5eRecipeDiet Diet) const { return Catalog.QueryIds(Namespace,Diet); }
EDnd5eOptionMatchStatus UDnd5eRecipeCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eRecipeCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eRecipeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eRecipeCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
