// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Loot/Dnd5eLootBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorLootDatasetSubsystem;
class UDnd5eLootCatalogObject;

class SDnd5eLootBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eLootBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eLootBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eLootBrowserTest;
#endif
 UDnd5eLootCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 void Overview(SVerticalBox& Box);
 TWeakObjectPtr<UDnd5eEditorLootDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eLootBrowserSelection> Selection;
};
