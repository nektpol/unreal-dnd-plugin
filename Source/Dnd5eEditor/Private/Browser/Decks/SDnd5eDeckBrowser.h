// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Decks/Dnd5eDeckBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Browser/Publications/SDnd5ePublicationBrowser.h"

class UDnd5eEditorDeckDatasetSubsystem;
class UDnd5eDeckCatalogObject;

class SDnd5eDeckBrowser : public SDnd5ePublicationBrowser
{
public:
 SLATE_BEGIN_ARGS(SDnd5eDeckBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eDeckBrowser() override;
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eDeckBrowserTest;
#endif
 UDnd5eDeckCatalogObject* Catalog() const;
 virtual FText Summary() const override;
 virtual void PopulateRows() override;
 virtual const FDnd5eRecordHeader& GetHeader() const override { return Selection->Record.Header; }
 virtual UObject* GetInspectorObject() const override { return Selection.Get(); }
 virtual void SelectRecord(const FDnd5eRecordId* Id) override;
 virtual void BuildImages(SVerticalBox& Box) override;
 void Overview(SVerticalBox& Box);
 void RecordLink(SVerticalBox& Box,const FDnd5eRecordId& Id,const FString& Title);
 FReply OpenRecord(FDnd5eRecordId Id);
 FReply ShowCard(int32 Index);
 int32 CardIndex=0;
 TWeakObjectPtr<UDnd5eEditorDeckDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eDeckBrowserSelection> Selection;
};
