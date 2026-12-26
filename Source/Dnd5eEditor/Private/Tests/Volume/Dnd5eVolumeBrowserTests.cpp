// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Browser/Volume/SDnd5eVolumeBrowser.h"
#include "Subsystems/Volume/Dnd5eEditorVolumeDatasetSubsystem.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Dnd5eVolumeFixtures.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVolumeBrowserTest,"Dnd5e.Volume.Editor.Navigation",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)

bool FDnd5eVolumeBrowserTest::RunTest(const FString& Parameters)
{
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorVolumeDatasetSubsystem>():nullptr;
 if (!TestNotNull(TEXT("Volume session"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));
 if (!TestNotNull(TEXT("Transient catalog property"),Property)) { return false; }
 TStrongObjectPtr<UDnd5eVolumeCatalogObject> Saved(Session->GetCatalog()),Catalog(NewObject<UDnd5eVolumeCatalogObject>());
 ON_SCOPE_EXIT
 {
  Property->SetObjectPropertyValue_InContainer(Session,Saved.Get());
  Session->OnCatalogChanged().Broadcast();
 };
 const auto Loaded=UDnd5eJsonVolumeLibrary::BuildCatalog(Catalog.Get(),Dnd5eVolumeFixtures::Documents());
 if (!TestTrue(TEXT("Fixture loads"),Loaded.Status==EDnd5eJsonReadStatus::Success&&Loaded.Records.Num()==2)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());
 const auto Browser=SNew(SDnd5eVolumeBrowser);
 TestEqual(TEXT("Two visible publications"),Browser->Volumes.Num(),2);
 Browser->FilterVolumes(FText::FromString(TEXT("Field Notes")));
 if (!TestEqual(TEXT("Alias filter"),Browser->Volumes.Num(),1)) { return false; }
 Browser->Open(Browser->Volumes[0]->Location);
 TestEqual(TEXT("Selected book"),Browser->Title().ToString(),FString(TEXT("Field Journal")));
 TestTrue(TEXT("Chapter navigation includes heading rows"),Browser->Navigation.Num()==4&&Browser->Passages.Num()>4);
 Browser->UpdateSearch(FText::FromString(TEXT("quiet")));
 if (!TestEqual(TEXT("Search finds text in another chapter"),Browser->Navigation.Num(),1)) { return false; }
 Browser->SelectNavigation(Browser->Navigation[0],ESelectInfo::Direct);
 TestEqual(TEXT("Search jump"),Browser->Current.ChapterIndex,1);
 Browser->Back();
 TestEqual(TEXT("Back restores chapter"),Browser->Current.ChapterIndex,0);
 Browser->Show(2);
 TestEqual(TEXT("Maps view"),Browser->Mode,2);
 Browser->Current.ImageIndex=0;
 Browser->Show(2);
 Browser->Show(3);
 TestEqual(TEXT("Link view"),Browser->Mode,3);
 TArray<FDnd5eDiagnostic> Issues;
 Catalog->ReplaceRecords({},Issues);
 Session->OnCatalogChanged().Broadcast();
 TestTrue(TEXT("Reload clears stale content and history"),Browser->Volumes.IsEmpty()&&Browser->Passages.IsEmpty()&&
  Browser->Navigation.IsEmpty()&&Browser->History.IsEmpty());
 return !HasAnyErrors();
}
#endif
