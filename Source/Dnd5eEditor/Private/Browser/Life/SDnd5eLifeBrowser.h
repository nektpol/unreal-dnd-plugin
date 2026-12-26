// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Life/Dnd5eLifeBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorBestiaryDatasetSubsystem;
class UDnd5eEditorClassDatasetSubsystem;
class UDnd5eEditorOriginDatasetSubsystem;
class UDnd5eEditorLifeDatasetSubsystem;
class UDnd5eLifeCatalogObject;

class SDnd5eLifeBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eLifeBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eLifeBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eLifeBrowserTest;
#endif
 UDnd5eLifeCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 void Overview(SVerticalBox& Box);
 TWeakObjectPtr<UDnd5eEditorLifeDatasetSubsystem> Session;
 TWeakObjectPtr<UDnd5eEditorBestiaryDatasetSubsystem> BestiarySession;
 TWeakObjectPtr<UDnd5eEditorClassDatasetSubsystem> Classes;
 TWeakObjectPtr<UDnd5eEditorOriginDatasetSubsystem> Origins;
 FDelegateHandle ClassChanged;
 FDelegateHandle OriginChanged;
 FDelegateHandle BestiaryChanged;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eLifeBrowserSelection> Selection;
};
