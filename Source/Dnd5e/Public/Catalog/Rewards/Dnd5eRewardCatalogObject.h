// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Rewards/Dnd5eRewardCatalog.h"
#include "Dnd5eRewardCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eRewardCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") bool ReplaceRecords(const TArray<FDnd5eReward>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eReward& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace,const FString& RewardType) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eReward& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Reward") int32 GetRecordCount() const;
private:
 FDnd5eRewardCatalog Catalog;
};
