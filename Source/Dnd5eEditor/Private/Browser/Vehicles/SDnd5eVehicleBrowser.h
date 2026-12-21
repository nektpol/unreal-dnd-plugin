// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Vehicles/Dnd5eVehicleBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorVehicleDatasetSubsystem;
class UDnd5eVehicleCatalogObject;

class SDnd5eVehicleBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eVehicleBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eVehicleBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eVehicleBrowserTest;
#endif
 UDnd5eVehicleCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 virtual void BuildImages(SVerticalBox& Box) override;
 TWeakObjectPtr<UDnd5eEditorVehicleDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eVehicleBrowserSelection> Selection;
};
