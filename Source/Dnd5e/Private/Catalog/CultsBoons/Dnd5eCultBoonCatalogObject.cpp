#include "Catalog/CultsBoons/Dnd5eCultBoonCatalogObject.h"
bool UDnd5eCultBoonCatalogObject::ReplaceRecords(const TArray<FDnd5eCultBoonRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eCultBoonCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCultBoonRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eCultBoonCatalogObject::QueryIds(const FString& Namespace,EDnd5eCultBoonKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eCultBoonCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eCultBoonCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eCultBoonRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eCultBoonCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
TArray<FDnd5eRecordId> UDnd5eCultBoonCatalogObject::FindPriorPrintings(const FDnd5eRecordId& Id) const { return Catalog.FindPriorPrintings(Id); }
