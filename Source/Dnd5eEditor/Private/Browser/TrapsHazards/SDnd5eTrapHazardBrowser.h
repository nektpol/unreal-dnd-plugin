// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/TrapsHazards/Dnd5eTrapHazardBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorTrapHazardDatasetSubsystem;
class UDnd5eTrapHazardCatalogObject;

class SDnd5eTrapHazardBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eTrapHazardBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eTrapHazardBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eTrapHazardBrowserTest;
#endif
 UDnd5eTrapHazardCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 virtual void BuildImages(SVerticalBox& Box) override;
 TWeakObjectPtr<UDnd5eEditorTrapHazardDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eTrapHazardBrowserSelection> Selection;
};
