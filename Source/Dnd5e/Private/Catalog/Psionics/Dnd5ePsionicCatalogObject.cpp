#include "Catalog/Psionics/Dnd5ePsionicCatalogObject.h"
bool UDnd5ePsionicCatalogObject::ReplaceRecords(const TArray<FDnd5ePsionic>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5ePsionicCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5ePsionic& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5ePsionicCatalogObject::QueryIds(const FString& Namespace,EDnd5ePsionicKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5ePsionicCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5ePsionicCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5ePsionic& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5ePsionicCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
