// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/VariantRules/Dnd5eVariantRuleBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorVariantRuleDatasetSubsystem;
class UDnd5eRuleDefinitionCatalogObject;

class SDnd5eVariantRuleBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eVariantRuleBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eVariantRuleBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eVariantRuleBrowserTest;
#endif
 UDnd5eRuleDefinitionCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 virtual void BuildImages(SVerticalBox& Box) override;
 void Reprints(SVerticalBox& Box);
 void PriorPrintings(SVerticalBox& Box);
 TWeakObjectPtr<UDnd5eEditorVariantRuleDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eVariantRuleBrowserSelection> Selection;
};
