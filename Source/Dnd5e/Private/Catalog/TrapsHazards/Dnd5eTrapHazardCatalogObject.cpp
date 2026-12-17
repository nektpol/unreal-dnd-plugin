#include "Catalog/TrapsHazards/Dnd5eTrapHazardCatalogObject.h"
bool UDnd5eTrapHazardCatalogObject::ReplaceRecords(const TArray<FDnd5eTrapHazardRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eTrapHazardCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eTrapHazardRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eTrapHazardCatalogObject::QueryIds(const FString& Namespace,EDnd5eTrapHazardKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eTrapHazardCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eTrapHazardCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eTrapHazardRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eTrapHazardCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
