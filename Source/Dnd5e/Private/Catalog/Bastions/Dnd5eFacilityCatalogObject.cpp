#include "Catalog/Bastions/Dnd5eFacilityCatalogObject.h"
bool UDnd5eFacilityCatalogObject::ReplaceRecords(const TArray<FDnd5eFacility>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eFacilityCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eFacility& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eFacilityCatalogObject::QueryIds(const FString& Namespace,EDnd5eFacilityKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eFacilityCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eFacilityCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eFacility& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eFacilityCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
