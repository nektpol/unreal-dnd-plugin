#include "Catalog/Rewards/Dnd5eRewardCatalogObject.h"
bool UDnd5eRewardCatalogObject::ReplaceRecords(const TArray<FDnd5eReward>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eRewardCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eReward& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eRewardCatalogObject::QueryIds(const FString& Namespace,const FString& RewardType) const { return Catalog.QueryIds(Namespace,RewardType); }
EDnd5eOptionMatchStatus UDnd5eRewardCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eRewardCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eReward& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eRewardCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }
