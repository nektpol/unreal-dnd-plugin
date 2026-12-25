// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Records/Dnd5eRecordHeader.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class SVerticalBox;
class SSearchBox;
class SWidgetSwitcher;
struct FDnd5eContentReferenceOccurrence;

struct FDnd5ePublicationBrowserRow
{
 FDnd5eRecordId Id;
 FString Name,Source,Kind;
 int32 SortGroup=0;
};
using FDnd5ePublicationRowPtr=TSharedPtr<FDnd5ePublicationBrowserRow>;

class SDnd5ePublicationBrowser : public SCompoundWidget
{
public:
 bool SelectById(const FDnd5eRecordId& Id);
protected:
 void ConstructBrowser(const FString& LoadLabel,FOnClicked Load,FOnClicked Settings,const TCHAR* FirstPage=TEXT("Stat Block"),bool bShowImages=true);
 void RefreshCatalog();
 FReply ShowPage(int32 Index);
 void AddRelations(const TArray<FDnd5eContentReferenceOccurrence>& Refs,const TArray<FDnd5eRecordProvenance>& OtherSources,
  TFunctionRef<bool(const FDnd5eRecordSelector&,TArray<FDnd5eRecordId>&)> Match);
 virtual FText Summary() const = 0;
 virtual void PopulateRows() = 0;
 virtual const FDnd5eRecordHeader& GetHeader() const = 0;
 virtual UObject* GetInspectorObject() const = 0;
 virtual void SelectRecord(const FDnd5eRecordId* Id) = 0;
 virtual void BuildImages(SVerticalBox& Box) {}
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<SListView<FDnd5ePublicationRowPtr>> List;
 TSharedPtr<SSearchBox> Search;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TArray<FDnd5ePublicationRowPtr> AllRows,Rows;
 FString Filter;
 bool bSync=false,bImagesBuilt=false;
private:
 void FilterChanged(const FText& Text);
 void FilterRows(bool bSelectFirst);
 void Selected(FDnd5ePublicationRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5ePublicationRowPtr Row,const TSharedRef<STableViewBase>& Owner);
};
