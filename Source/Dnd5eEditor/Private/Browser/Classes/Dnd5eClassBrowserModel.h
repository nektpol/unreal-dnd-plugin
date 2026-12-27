// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Catalog/Classes/Dnd5eClassCatalogObject.h"

struct FDnd5eClassBrowserRow
{
 FDnd5eRecordId Id;
 FString Name,Source,Label;
};
using FDnd5eClassBrowserRowPtr=TSharedPtr<FDnd5eClassBrowserRow>;
struct FDnd5eClassBrowserFeature
{
 FDnd5eClassRecord Record;
 FDnd5eClassFeatureLink Link;
 bool bResolved = false;
 bool bSubclass = false;
 int32 Level = 0;
 int32 OrderAtLevel = 0;
 FString SubclassName;
};
class FDnd5eClassBrowserModel
{
public:
 void Refresh(UDnd5eClassCatalogObject* Catalog);
 void SetFilter(const FString& Text);
 bool SelectClass(const FDnd5eRecordId& Id);
 bool SetSubclassSelected(const FDnd5eRecordId& Id, bool bSelected);
 bool IsSubclassSelected(const FDnd5eRecordId& Id) const;
 void ClearSelection();
 const TArray<FDnd5eClassBrowserRowPtr>& GetRows() const { return VisibleRows; }
 const TArray<FDnd5eClassBrowserRowPtr>& GetSubclasses() const { return Subclasses; }
 const TArray<FDnd5eClassBrowserFeature>& GetFeatures() const { return Features; }
 int32 GetClassCount() const { return AllRows.Num(); }
 bool HasClass() const { return bHasClass; }

 const FDnd5eClassRecord& GetClass() const { return SelectedClass; }
 const TArray<FDnd5eClassRecord>& GetSelectedSubclasses() const { return SelectedSubclasses; }
private:
 void FilterRows();
 void RebuildFeatures();
 TWeakObjectPtr<UDnd5eClassCatalogObject> Catalog;
 FString Filter;
 TArray<FDnd5eClassBrowserRowPtr> AllRows,VisibleRows,Subclasses;
 TArray<FDnd5eClassBrowserFeature> Features;
 FDnd5eClassRecord SelectedClass;
 TArray<FDnd5eClassRecord> SelectedSubclasses;
 bool bHasClass=false;
};
