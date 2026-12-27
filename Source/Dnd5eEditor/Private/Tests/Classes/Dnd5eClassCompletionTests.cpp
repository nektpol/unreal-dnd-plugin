// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Classes/Dnd5eClassContentLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Browser/Classes/SDnd5eClassBrowser.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Dnd5eBrowserLabels.h"
#include "Settings/Classes/Dnd5eEditorClassDatasetSettings.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Editor.h"
#include "ImageUtils.h"
#include "Misc/ScopeExit.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "UObject/UnrealType.h"
#include "UObject/GarbageCollection.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Dnd5eTags.h"
namespace
{
 FDnd5eJsonDocument Fixture()
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("class-complete");D.Context.RelativeFilePath=TEXT("fixture.json");
  D.JsonText=TEXT(R"json({"class":[{"name":"Invented","source":"SYN","entries":["See {@spell Beacon|SYN}."],"classFeatures":["Gift|Invented|SYN|1|SYN"],"reprintedAs":["Invented|ALT"],"startingEquipment":{"default":["Read {@item Rope|SYN}."],"defaultData":[{"_":["blade|SYN"]}]},"additionalSpells":[{"known":{"1":["beacon|SYN"]}}],"optionalfeatureProgression":[{"name":"Techniques","featureType":["EI"],"progression":{"1":1},"required":{"1":["Technique|SYN"]}}]}],"classFluff":[{"name":"Invented","source":"SYN","images":[{"type":"image","href":{"type":"internal","path":"sample.png"},"title":"Original sample","credit":"Synthetic fixture","altText":"Tiny sample"}]}]})json");return D;
 }
 int32 ImageCount(SWidget& Widget)
 { int32 Count=Widget.GetTypeAsString()==TEXT("SImage")?1:0;auto* Children=Widget.GetChildren();for (int32 I=0;I<Children->Num();++I) { Count+=ImageCount(*Children->GetChildAt(I)); }return Count; }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassReferenceInventoryTest,"Dnd5e.Classes.References.StructuredAndContent",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassReferenceInventoryTest::RunTest(const FString& Parameters)
{
 const auto Read=FDnd5eJsonClassReader::ReadDocuments({Fixture()});if (!TestTrue(TEXT("Reference fixture converts"),Read.Status==EDnd5eJsonReadStatus::Success)) { for (const auto& D:Read.Diagnostics) { AddError(D.Message); }return false; }
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;const auto Owner=Read.Records[0];
 TestTrue(TEXT("Content and structured references collect"),UDnd5eClassContentLibrary::CollectClassReferences(Owner,Refs,Issues));
 TestEqual(TEXT("Seven independent reference occurrences"),Refs.Num(),7);
 for (const FString& Path:{TEXT("/Description/0"),TEXT("/StartingEquipment/DefaultDescription/0"),TEXT("/Features/0/EffectiveSelector"),TEXT("/ReprintSelectors/0"),TEXT("/AdditionalSpells/0/Grants/0/Spells/0/Selector"),TEXT("/GrantProgressions/0/Steps/0/Required/0"),TEXT("/StartingEquipment/Choices/0/Options/0/Items/0/Item")})
 { TestTrue(FString(TEXT("Located reference: "))+Path,Refs.ContainsByPredicate([&](const auto& V){return V.ContentPath.StartsWith(Path);})); }
 auto Broken=Owner;Broken.AdditionalSpells[0].Grants[0].Spells[0].Selector.Name.Reset();TestTrue(TEXT("Later malformed selector resets all output atomically"),!UDnd5eClassContentLibrary::CollectClassReferences(Broken,Refs,Issues)&&Refs.IsEmpty()&&!Issues.IsEmpty());
 TestTrue(TEXT("Collection preserves the source owner"),Owner.AdditionalSpells[0].Grants[0].Spells[0].Selector.Name==TEXT("beacon"));
 TestNotNull(TEXT("Collector is available to Blueprint callers"),UDnd5eClassContentLibrary::StaticClass()->FindFunctionByName(TEXT("CollectClassReferences")));
 TestEqual(TEXT("Readable feat category keeps its source code"),Dnd5eBrowserLabels::OptionType(TEXT("EB"),true),FString(TEXT("Epic Boon (EB)")));TestEqual(TEXT("Custom type codes stay intact"),Dnd5eBrowserLabels::OptionType(TEXT("CUSTOM"),false),FString(TEXT("CUSTOM")));
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassArtworkTest,"Dnd5e.Classes.Editor.ArtworkAndReferencePages",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassArtworkTest::RunTest(const FString& Parameters)
{
 auto* Session=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>():nullptr;if (!TestNotNull(TEXT("Class session exists"),Session)) { return false; }
 auto* Property=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Catalog"));const TStrongObjectPtr<UDnd5eClassCatalogObject> Original(Session->GetCatalog()),Catalog(NewObject<UDnd5eClassCatalogObject>());
 auto* OptionProperty=FindFProperty<FObjectPropertyBase>(Session->GetClass(),TEXT("Options"));const TStrongObjectPtr<UDnd5eOptionCatalogObject> OriginalOptions(Session->GetOptionCatalog()),OptionCatalog(NewObject<UDnd5eOptionCatalogObject>());
 auto* Settings=GetMutableDefault<UDnd5eEditorClassDatasetSettings>();const FString PreviousRoot=Settings->ArtworkRoot.Path;
 const FString Saved=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());const FString Root=FPaths::Combine(Saved,TEXT("Automation/ClassArtwork"),FGuid::NewGuid().ToString(EGuidFormats::Digits));if (!TestTrue(TEXT("Fixture cleanup stays within Saved"),FPaths::IsUnderDirectory(Root,Saved))) { return false; }
 IFileManager::Get().MakeDirectory(*Root,true);Settings->ArtworkRoot.Path=Root;
 ON_SCOPE_EXIT { Property->SetObjectPropertyValue_InContainer(Session,Original.Get());OptionProperty->SetObjectPropertyValue_InContainer(Session,OriginalOptions.Get());Session->OnCatalogChanged().Broadcast();Settings->ArtworkRoot.Path=PreviousRoot;IFileManager::Get().DeleteDirectory(*Root,false,true); };
 TArray<FColor> Pixels;Pixels.Init(FColor::Red,4);TArray64<uint8> Png;FImageUtils::PNGCompressImageArray(2,2,TArrayView64<const FColor>(Pixels.GetData(),Pixels.Num()),Png);TestTrue(TEXT("Save generated fixture artwork"),FFileHelper::SaveArrayToFile(Png,*FPaths::Combine(Root,TEXT("sample.png"))));
 const auto Read=UDnd5eJsonClassLibrary::BuildCatalog(Catalog.Get(),{Fixture()});if (!TestTrue(TEXT("Artwork fixture imports"),Read.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 auto OD=Fixture();OD.JsonText=TEXT(R"json({"feat":[{"name":"Gift","source":"SYN","entries":[]}],"featFluff":[{"name":"Gift","source":"SYN","images":[{"type":"image","href":{"type":"internal","path":"sample.png"}}]}]})json");const auto Options=UDnd5eJsonOptionLibrary::BuildCatalog(OptionCatalog.Get(),{OD});if (!TestTrue(TEXT("Option artwork fixture imports"),Options.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 Property->SetObjectPropertyValue_InContainer(Session,Catalog.Get());OptionProperty->SetObjectPropertyValue_InContainer(Session,OptionCatalog.Get());const auto Widget=SNew(SDnd5eClassBrowser);
 TestTrue(TEXT("Artwork remains unloaded until its page opens"),!Widget->bArtworkBuilt&&Widget->SelectedArtwork.Num()==1);Widget->ShowPage(SDnd5eClassBrowser::EPage::Images);
 TestTrue(TEXT("Image page loads the actual local image"),Widget->bArtworkBuilt&&Widget->GetActivePage()==SDnd5eClassBrowser::EPage::Images&&ImageCount(*Widget->Pages[SDnd5eClassBrowser::EPage::Images])==1);
 FDnd5eMediaReference Media;Media.Kind=EDnd5eMediaReferenceKind::DatasetRelative;Media.RelativePath=TEXT("sample.png");const auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,Root,64);if (TestTrue(TEXT("Shared artwork loader decodes PNG"),Art.IsValid()))
 { const TWeakObjectPtr<UTexture2D> Weak(Art->Texture.Get());CollectGarbage(RF_NoFlags);TestTrue(TEXT("Artwork ownership survives GC"),Weak.IsValid()&&Art->Brush.GetResourceObject()==Weak.Get()); }
 Media.RelativePath=TEXT("../escape.png");TestFalse(TEXT("Artwork rejects parent traversal"),Dnd5eBrowserArtwork::LoadLocal(Media,Root,64).IsValid());Media.Kind=EDnd5eMediaReferenceKind::ExternalUrl;Media.Url=TEXT("https://example.invalid/art.png");TestFalse(TEXT("Local artwork loader does not fetch external references"),Dnd5eBrowserArtwork::LoadLocal(Media,Root,64).IsValid());
 TestTrue(TEXT("Option artwork selects its own context"),Widget->SelectOptionById(Options.Records[0].Header.RecordId)&&Widget->ArtworkLabel==TEXT("Gift"));Widget->ShowPage(SDnd5eClassBrowser::EPage::Images);TestEqual(TEXT("Option Images shows the option"),Widget->ArtworkLabel,FString(TEXT("Gift")));Widget->ShowPage(SDnd5eClassBrowser::EPage::Lore);Widget->ShowPage(SDnd5eClassBrowser::EPage::Images);TestEqual(TEXT("Returning through class lore restores class artwork context"),Widget->ArtworkLabel,FString(TEXT("Invented")));
 Widget->ShowPage(SDnd5eClassBrowser::EPage::Options);Widget->ShowPage(SDnd5eClassBrowser::EPage::Images);
 TestEqual(TEXT("Reopening Images from the option restores its artwork"),Widget->ArtworkLabel,FString(TEXT("Gift")));
 TestFalse(TEXT("Reference inventory is lazy"),Widget->bReferencesBuilt);Widget->ShowPage(SDnd5eClassBrowser::EPage::References);TestTrue(TEXT("Reference page opens with complete owner data"),Widget->bReferencesBuilt&&Widget->GetActivePage()==SDnd5eClassBrowser::EPage::References);
 TArray<FDnd5eDiagnostic> Issues;Catalog->ReplaceRecords({},Issues);Session->OnCatalogChanged().Broadcast();TestTrue(TEXT("Reload clears removed artwork and typed records"),Widget->SelectedArtwork.IsEmpty()&&Widget->Selection->Class.Header.DisplayName.IsEmpty());
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassCompletionSnapshotTest,"Dnd5e.Classes.Local.ReferenceAndArtworkAudit",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassCompletionSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eClassesRoot="),Root)) { AddInfo(TEXT("No supplied class directory; portable cases remain independent."));return true; }
 FString ArtworkRoot;const bool Artwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eBestiaryArtworkRoot="),ArtworkRoot);const TStrongObjectPtr<UDnd5eClassCatalogObject> Catalog(NewObject<UDnd5eClassCatalogObject>());const auto Read=UDnd5eJsonClassLibrary::LoadCatalog(Catalog.Get(),Root,TEXT("class-final"),true);
 if (!TestTrue(TEXT("Complete class snapshot imports"),Read.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 int32 Occurrences=0,Declared=0,LocalImages=0,MissingImages=0,Decoded=0;TSet<FString> Images;
 for (const auto& R:Read.Records)
 {
  TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;TestTrue(TEXT("Every class record has traversable Content and declarations"),UDnd5eClassContentLibrary::CollectClassReferences(R,Refs,Issues));Occurrences+=Refs.Num();
  for (const auto& Ref:Refs) { Declared+=!Ref.ContentPath.StartsWith(TEXT("/Description"))&&!Ref.ContentPath.StartsWith(TEXT("/LevelTables"))&&!Ref.ContentPath.StartsWith(TEXT("/SupplementaryContent")); }
  for (const auto& B:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent I;if (!UDnd5eContentLibrary::TryGetImage(B,I)||I.Resource.Kind!=EDnd5eMediaReferenceKind::DatasetRelative||Images.Contains(I.Resource.RelativePath)) { continue; }Images.Add(I.Resource.RelativePath);++LocalImages;
   if (Artwork) { auto Art=Dnd5eBrowserArtwork::LoadLocal(I.Resource,ArtworkRoot,160);if (!Art) { ++MissingImages;AddError(TEXT("Class image cannot decode: ")+I.Resource.RelativePath); }else { ++Decoded; } }
  }
 }
 TestTrue(TEXT("Structured declarations contribute to reference inventory"),Declared>2042);if (Artwork) { TestEqual(TEXT("All unique class artwork references decode locally"),MissingImages,0);TestTrue(TEXT("Snapshot includes decoded artwork"),Decoded>0); }
 const FString Report=FString::Printf(TEXT("Metric\tCount\nClassRecords\t%d\nReferenceOccurrences\t%d\nStructuredOccurrences\t%d\nUniqueLocalImages\t%d\nDecodedImages\t%d\nMissingImages\t%d\n"),Read.Records.Num(),Occurrences,Declared,LocalImages,Decoded,MissingImages);
 const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/ClassAudit"));IFileManager::Get().MakeDirectory(*Folder,true);FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Folder,TEXT("inspection-coverage.tsv")));AddInfo(Report);return !HasAnyErrors();
}
#endif
