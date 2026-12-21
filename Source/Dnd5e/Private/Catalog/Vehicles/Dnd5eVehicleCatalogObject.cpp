#include "Catalog/Vehicles/Dnd5eVehicleCatalogObject.h"
bool UDnd5eVehicleCatalogObject::ReplaceRecords(const TArray<FDnd5eVehicleRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eVehicleCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVehicleRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eVehicleCatalogObject::QueryIds(const FString& Namespace,EDnd5eVehicleKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eVehicleCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eVehicleCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eVehicleRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eVehicleCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
