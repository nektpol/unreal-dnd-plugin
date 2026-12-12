#include "Catalog/Origins/Dnd5eOriginCatalogObject.h"
bool UDnd5eOriginCatalogObject::ReplaceRecords(const TArray<FDnd5eOriginRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eOriginCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eOriginRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eOriginCatalogObject::QueryIds(const FString& Namespace,FGameplayTag Category) const { return Catalog.QueryIds(Namespace,Category); }
EDnd5eOptionMatchStatus UDnd5eOriginCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eOriginCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eOriginRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eOriginCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
