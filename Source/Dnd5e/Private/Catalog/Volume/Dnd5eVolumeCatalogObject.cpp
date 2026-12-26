#include "Catalog/Volume/Dnd5eVolumeCatalogObject.h"
bool UDnd5eVolumeCatalogObject::ReplaceRecords(const TArray<FDnd5eVolumeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues) { return Catalog.ReplaceRecords(Values,Issues); }
bool UDnd5eVolumeCatalogObject::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVolumeRecord& Out) const { return Catalog.TryGetRecord(Id,Out); }
TArray<FDnd5eRecordId> UDnd5eVolumeCatalogObject::QueryIds(const FString& Namespace) const { return Catalog.QueryIds(Namespace); }
EDnd5eOptionMatchStatus UDnd5eVolumeCatalogObject::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& Selector,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.MatchSelector(Namespace,Selector,Candidates); }
EDnd5eOptionMatchStatus UDnd5eVolumeCatalogObject::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Reference,FDnd5eVolumeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const { return Catalog.ResolveReference(Namespace,Reference,Out,Candidates); }
int32 UDnd5eVolumeCatalogObject::GetRecordCount() const { return Catalog.GetRecordCount(); }

bool UDnd5eVolumeCatalogObject::TryGetChapter(const FDnd5eRecordId& Id,int32 ChapterIndex,FDnd5eVolumeChapter& Out) const
{
 return Catalog.TryGetChapter(Id,ChapterIndex,Out);
}

bool UDnd5eVolumeCatalogObject::FindDocument(const FString& Namespace,FGameplayTag Kind,const FString& DocumentId,FDnd5eRecordId& Out) const
{
 return Catalog.FindDocument(Namespace,Kind,DocumentId,Out);
}

bool UDnd5eVolumeCatalogObject::FindArea(const FDnd5eRecordId& Id,const FString& Anchor,FDnd5eVolumeLocation& Out) const
{
 return Catalog.FindArea(Id,Anchor,Out);
}

bool UDnd5eVolumeCatalogObject::FollowLink(const FDnd5eRecordId& From,const FDnd5eVolumeLink& Link,FDnd5eVolumeLocation& Out) const
{
 return Catalog.FollowLink(From,Link,Out);
}

bool UDnd5eVolumeCatalogObject::FindIndexHeading(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 HeadingIndex,FDnd5eVolumeLocation& Out) const
{
 return Catalog.FindIndexHeading(Id,ChapterIndex,HeadingIndex,Out);
}

bool UDnd5eVolumeCatalogObject::FindMapParent(const FDnd5eRecordId& Id,int32 ChapterIndex,int32 ImageIndex,FDnd5eVolumeLocation& Out) const
{
 return Catalog.FindMapParent(Id,ChapterIndex,ImageIndex,Out);
}

TArray<FDnd5eVolumeLocation> UDnd5eVolumeCatalogObject::SearchChapters(const FDnd5eRecordId& Id,const FString& Text,int32 Limit) const
{
 return Catalog.SearchChapters(Id,Text,Limit);
}
