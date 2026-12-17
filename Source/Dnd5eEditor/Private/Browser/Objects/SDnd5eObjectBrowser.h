// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Objects/Dnd5eObjectBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorObjectDatasetSubsystem;
class UDnd5eObjectCatalogObject;

class SDnd5eObjectBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eObjectBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eObjectBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eObjectBrowserTest;
#endif
 UDnd5eObjectCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 virtual void BuildImages(SVerticalBox& Box) override;
 TWeakObjectPtr<UDnd5eEditorObjectDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eObjectBrowserSelection> Selection;
};
