#include "Catalog/Life/Dnd5eLifeCatalogObject.h"
bool UDnd5eLifeCatalogObject::ReplaceRecords(const TArray<FDnd5eLifeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eLifeCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLifeRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eLifeCatalogObject::QueryIds(const FString& Namespace) const { return Catalog.QueryIds(Namespace); }
EDnd5eOptionMatchStatus UDnd5eLifeCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eLifeCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eLifeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eLifeCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
