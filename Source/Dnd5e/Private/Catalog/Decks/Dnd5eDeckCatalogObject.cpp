#include "Catalog/Decks/Dnd5eDeckCatalogObject.h"
bool UDnd5eDeckCatalogObject::ReplaceRecords(const TArray<FDnd5eDeckRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eDeckCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eDeckRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eDeckCatalogObject::QueryIds(const FString& Namespace,EDnd5eDeckKind Kind) const { return Catalog.QueryIds(Namespace,Kind); }
EDnd5eOptionMatchStatus UDnd5eDeckCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eDeckCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eDeckRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eDeckCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
TArray<FDnd5eRecordId> UDnd5eDeckCatalogObject::FindContainingDecks(const FDnd5eRecordId& CardId) const { return Catalog.FindContainingDecks(CardId); }
