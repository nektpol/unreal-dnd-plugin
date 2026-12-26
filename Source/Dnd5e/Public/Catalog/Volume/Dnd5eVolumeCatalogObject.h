// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Catalog/Volume/Dnd5eVolumeCatalog.h"
#include "Dnd5eVolumeCatalogObject.generated.h"
UCLASS(BlueprintType, Transient)
class DND5E_API UDnd5eVolumeCatalogObject : public UObject
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool ReplaceRecords(const TArray<FDnd5eVolumeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVolumeRecord& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") TArray<FDnd5eRecordId> QueryIds(const FString& Namespace) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eVolumeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool TryGetChapter(const FDnd5eRecordId& Id,int32 ChapterIndex,FDnd5eVolumeChapter& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool FindDocument(const FString& Namespace,FGameplayTag Kind,const FString& DocumentId,FDnd5eRecordId& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool FindArea(const FDnd5eRecordId& Id,const FString& Anchor,FDnd5eVolumeLocation& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool FollowLink(const FDnd5eRecordId& From,const FDnd5eVolumeLink& Link,FDnd5eVolumeLocation& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool FindIndexHeading(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 HeadingIndex,FDnd5eVolumeLocation& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") bool FindMapParent(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 ImageIndex,FDnd5eVolumeLocation& Out) const;
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") TArray<FDnd5eVolumeLocation> SearchChapters(const FDnd5eRecordId& Id,const FString& Text,int32 Limit) const;
 const FDnd5eVolumeRecord* FindRecord(const FDnd5eRecordId& Id) const { return Catalog.FindRecord(Id); }
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume") int32 GetRecordCount() const;
private:
 FDnd5eVolumeCatalog Catalog;
};
