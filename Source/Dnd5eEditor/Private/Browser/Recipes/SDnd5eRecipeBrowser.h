// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Recipes/Dnd5eRecipeBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorRecipeDatasetSubsystem;
class UDnd5eRecipeCatalogObject;

class SDnd5eRecipeBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eRecipeBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eRecipeBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eRecipeBrowserTest;
#endif
 UDnd5eRecipeCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 void Overview(SVerticalBox& Box);
 virtual void BuildImages(SVerticalBox& Box) override;
 TWeakObjectPtr<UDnd5eEditorRecipeDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eRecipeBrowserSelection> Selection;
};
