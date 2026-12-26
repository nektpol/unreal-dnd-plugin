#include "Catalog/Encounter/Dnd5eEncounterCatalogObject.h"
bool UDnd5eEncounterCatalogObject::ReplaceRecords(const TArray<FDnd5eEncounterRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eEncounterCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eEncounterRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eEncounterCatalogObject::QueryIds(const FString& Namespace) const { return Catalog.QueryIds(Namespace); }
EDnd5eOptionMatchStatus UDnd5eEncounterCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eEncounterCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eEncounterRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eEncounterCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
