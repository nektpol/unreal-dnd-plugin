#include "Catalog/Objects/Dnd5eObjectCatalogObject.h"
bool UDnd5eObjectCatalogObject::ReplaceRecords(const TArray<FDnd5eObjectRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eObjectCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eObjectRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eObjectCatalogObject::QueryIds(const FString& Namespace,EDnd5eObjectKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eObjectCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eObjectCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eObjectRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eObjectCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
