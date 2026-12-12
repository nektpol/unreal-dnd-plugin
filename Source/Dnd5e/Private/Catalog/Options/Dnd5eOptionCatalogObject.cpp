#include "Catalog/Options/Dnd5eOptionCatalogObject.h"
bool UDnd5eOptionCatalogObject::ReplaceRecords(const TArray<FDnd5eCharacterOption>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eOptionCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eCharacterOption& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eOptionCatalogObject::QueryIds(const FString& Namespace,FGameplayTag Category) const { return Catalog.QueryIds(Namespace,Category); }
TArray<FDnd5eRecordId> UDnd5eOptionCatalogObject::QueryProgression(const FString& Namespace,const FDnd5eGrantProgression& Progression) const { return Catalog.QueryProgression(Namespace,Progression); }
EDnd5eOptionMatchStatus UDnd5eOptionCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eOptionCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eCharacterOption& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eOptionCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
