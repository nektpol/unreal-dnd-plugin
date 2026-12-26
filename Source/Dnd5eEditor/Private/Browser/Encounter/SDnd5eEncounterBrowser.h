// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Encounter/Dnd5eEncounterBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorBestiaryDatasetSubsystem;
class UDnd5eEditorEncounterDatasetSubsystem;
class UDnd5eEncounterCatalogObject;

class SDnd5eEncounterBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eEncounterBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eEncounterBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eEncounterBrowserTest;
#endif
 UDnd5eEncounterCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 void Overview(SVerticalBox& Box);
 TWeakObjectPtr<UDnd5eEditorEncounterDatasetSubsystem> Session;
 TWeakObjectPtr<UDnd5eEditorBestiaryDatasetSubsystem> BestiarySession;
 FDelegateHandle BestiaryChanged;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eEncounterBrowserSelection> Selection;
};
