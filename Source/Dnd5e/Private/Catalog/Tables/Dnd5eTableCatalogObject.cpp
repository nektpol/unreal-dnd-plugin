#include "Catalog/Tables/Dnd5eTableCatalogObject.h"
bool UDnd5eTableCatalogObject::ReplaceRecords(const TArray<FDnd5eTableRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eTableCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eTableRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eTableCatalogObject::QueryIds(const FString& Namespace,EDnd5eTableKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eTableCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eTableCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eTableRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eTableCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
