// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/CultsBoons/Dnd5eCultBoonBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorCultBoonDatasetSubsystem;
class UDnd5eCultBoonCatalogObject;

class SDnd5eCultBoonBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eCultBoonBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eCultBoonBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eCultBoonBrowserTest;
#endif
 UDnd5eCultBoonCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 void Overview(SVerticalBox& Box);
 void PriorPrintings(SVerticalBox& Box);
 TWeakObjectPtr<UDnd5eEditorCultBoonDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eCultBoonBrowserSelection> Selection;
};
