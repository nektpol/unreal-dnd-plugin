#include "Catalog/Homecrafts/Dnd5eHomecraftCatalogObject.h"
bool UDnd5eHomecraftCatalogObject::ReplaceRecords(const TArray<FDnd5eHomecraftRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eHomecraftCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eHomecraftRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eHomecraftCatalogObject::QueryIds(const FString& Namespace,EDnd5eHomecraftLevel Level) const { return Catalog.QueryIds(Namespace,Level); }
EDnd5eOptionMatchStatus UDnd5eHomecraftCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eHomecraftCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eHomecraftRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eHomecraftCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
