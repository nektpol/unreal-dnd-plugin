// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Volume/Dnd5eVolumeRecord.h"
#include "Catalog/Options/Dnd5eOptionCatalog.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
class DND5E_API FDnd5eVolumeCatalog
{
public:
 bool ReplaceRecords(const TArray<FDnd5eVolumeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues);
 bool TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVolumeRecord& Out) const;
 TArray<FDnd5eRecordId> QueryIds(const FString& Namespace) const;
 EDnd5eOptionMatchStatus MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const;
 EDnd5eOptionMatchStatus ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eVolumeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const;
 bool TryGetChapter(const FDnd5eRecordId& Id,int32 ChapterIndex,FDnd5eVolumeChapter& Out) const;
 bool FindDocument(const FString& Namespace,FGameplayTag Kind,const FString& DocumentId,FDnd5eRecordId& Out) const;
 bool FindArea(const FDnd5eRecordId& Id,const FString& Anchor,FDnd5eVolumeLocation& Out) const;
 bool FollowLink(const FDnd5eRecordId& From,const FDnd5eVolumeLink& Link,FDnd5eVolumeLocation& Out) const;
 bool FindIndexHeading(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 HeadingIndex,FDnd5eVolumeLocation& Out) const;
 bool FindMapParent(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 ImageIndex,FDnd5eVolumeLocation& Out) const;
 TArray<FDnd5eVolumeLocation> SearchChapters(const FDnd5eRecordId& Id,const FString& Text,int32 Limit) const;
 const FDnd5eVolumeRecord* FindRecord(const FDnd5eRecordId& Id) const;
 int32 GetRecordCount() const { return Records.Num(); }
private:
 TMap<FString,int32> Documents;
 TMap<FDnd5eRecordId,TMap<FString,FDnd5eVolumeLocation>> Anchors;
 TArray<FDnd5eVolumeRecord> Records;
 TMap<FDnd5eRecordId,int32> Indices;
};
