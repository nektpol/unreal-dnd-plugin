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
};
class FDnd5eClassBrowserModel
{
public:
 void Refresh(UDnd5eClassCatalogObject* Catalog);
 void SetFilter(const FString& Text);
 bool SelectClass(const FDnd5eRecordId& Id);
 bool SelectSubclass(const FDnd5eRecordId& Id);
 void ClearSelection();
 const TArray<FDnd5eClassBrowserRowPtr>& GetRows() const { return VisibleRows; }
 const TArray<FDnd5eClassBrowserRowPtr>& GetSubclasses() const { return Subclasses; }
 const TArray<FDnd5eClassBrowserFeature>& GetFeatures() const { return Features; }
 int32 GetClassCount() const { return AllRows.Num(); }
 bool HasClass() const { return bHasClass; }
 bool HasSubclass() const { return bHasSubclass; }
 const FDnd5eClassRecord& GetClass() const { return SelectedClass; }
 const FDnd5eClassRecord& GetSubclass() const { return SelectedSubclass; }
private:
 void FilterRows();
 void RebuildFeatures();
 TWeakObjectPtr<UDnd5eClassCatalogObject> Catalog;
 FString Filter;
 TArray<FDnd5eClassBrowserRowPtr> AllRows,VisibleRows,Subclasses;
 TArray<FDnd5eClassBrowserFeature> Features;
 FDnd5eClassRecord SelectedClass,SelectedSubclass;
 bool bHasClass=false,bHasSubclass=false;
};
