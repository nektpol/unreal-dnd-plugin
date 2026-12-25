#include "Catalog/Deities/Dnd5eDeityCatalogObject.h"
bool UDnd5eDeityCatalogObject::ReplaceRecords(const TArray<FDnd5eDeityRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eDeityCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeityRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eDeityCatalogObject::QueryIds(const FString& Namespace) const { return Catalog.QueryIds(Namespace); }
EDnd5eOptionMatchStatus UDnd5eDeityCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eDeityCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eDeityRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eDeityCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
TArray<FDnd5eRecordId> UDnd5eDeityCatalogObject::FindRelatedPrintings(const FDnd5eRecordId& DeityId) const { return Catalog.FindRelatedPrintings(DeityId); }
