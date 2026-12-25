// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Deities/Dnd5eDeityBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorDeityDatasetSubsystem;
class UDnd5eDeityCatalogObject;

class SDnd5eDeityBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eDeityBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eDeityBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eDeityBrowserTest;
#endif
 UDnd5eDeityCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 virtual void BuildImages(SVerticalBox& Box) override;
 void Overview(SVerticalBox& Box);
 void Related(SVerticalBox& Box,const TArray<FDnd5eContentReferenceOccurrence>& Refs);
 TWeakObjectPtr<UDnd5eEditorDeityDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eDeityBrowserSelection> Selection;
};
