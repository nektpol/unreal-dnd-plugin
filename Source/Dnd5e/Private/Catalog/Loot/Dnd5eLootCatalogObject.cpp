#include "Catalog/Loot/Dnd5eLootCatalogObject.h"
bool UDnd5eLootCatalogObject::ReplaceRecords(const TArray<FDnd5eLootRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eLootCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLootRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eLootCatalogObject::QueryIds(const FString& Namespace,EDnd5eLootKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eLootCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eLootCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eLootRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eLootCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }

bool UDnd5eLootCatalogObject::FindByType(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,const FString& Type,FDnd5eLootRecord& Out) const
{
 return Catalog.FindByType(Namespace,Source,Kind,Type,Out);
}
bool UDnd5eLootCatalogObject::FindByChallenge(const FString& Namespace,const FString& Source,EDnd5eLootKind Kind,int32 Challenge,FDnd5eLootRecord& Out) const
{
 return Catalog.FindByChallenge(Namespace,Source,Kind,Challenge,Out);
}
