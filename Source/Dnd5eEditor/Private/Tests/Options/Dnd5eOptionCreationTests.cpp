// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Options/Dnd5eOptionLibrary.h"
#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Dnd5eTags.h"

namespace
{
 FDnd5eJsonDocument CreationDocument(const FString& Json,const FString& File=TEXT("charcreationoptions.json"))
 {
  FDnd5eJsonDocument D;
  D.Context.DatasetNamespace=TEXT("creation-test");
  D.Context.RelativeFilePath=File;
  D.JsonText=Json;
  return D;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCreationReferencesTest,"Dnd5e.Options.Creation.ReferenceIdentityAndNotes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCreationReferencesTest::RunTest(const FString& Parameters)
{
 const auto Primary=CreationDocument(TEXT(R"json({
  "charoption":[
   {"name":"Signal","source":"SYN","optionType":["CS","FUTURE"],"hasFluffImages":true,
    "entries":["Follow {@charoption Echo|SYN|the echo} or {@charoption Echo}."],
    "prerequisite":[{"race":[{"name":"Invented folk"}],"note":"Also see {@feat Echo|SYN}."}],
    "reprintedAs":["Echo|SYN",{"tag":"background","uid":"Echo|NEXT"}]},
   {"name":"Echo","source":"SYN","optionType":["DG"],"entries":["Echo."]},
   {"name":"Echo","source":"ALT","optionType":["SG"],"entries":["Alternate."]}],
  "feat":[{"name":"Echo","source":"SYN","entries":["Feat."]}],
  "optionalfeature":[{"name":"Echo","source":"SYN","featureType":["EI"],"entries":["Feature."]}]
 })json"));
 const auto Extra=CreationDocument(TEXT(R"json({"charoptionFluff":[{"name":"Echo","source":"SYN","entries":["Creation lore."]}]})json"),TEXT("fluff-charcreationoptions.json"));
 TStrongObjectPtr<UDnd5eOptionCatalogObject> Catalog(NewObject<UDnd5eOptionCatalogObject>());
 const auto Read=UDnd5eJsonOptionLibrary::BuildCatalog(Catalog.Get(),{Extra,Primary});
 if (!TestTrue(TEXT("Categories and publications coexist"),Read.Status==EDnd5eJsonReadStatus::Success&&Read.Records.Num()==5&&Read.SupplementsAttached==1)) { return false; }
 const auto* Signal=Read.Records.FindByPredicate([](const auto& R){return R.Identity.Name==TEXT("Signal");});
 if (!TestNotNull(TEXT("Signal is available"),Signal)) { return false; }
 TestTrue(TEXT("Explicit image hint is independent of loaded media"),Signal->SupplementaryImagesHint==EDnd5eDataAvailability::Present&&!Signal->bHasSupplementaryContent);
 TestTrue(TEXT("Open type codes stay ordered"),Signal->CreationTypes.Num()==2&&Dnd5eOptionBrowserDetails::KindLabel(*Signal).Contains(TEXT("Character Secret, FUTURE")));
 TestTrue(TEXT("Source omitted on species choice"),Signal->Prerequisites.Num()==1&&Signal->Prerequisites[0].AllOf.Num()==1&&
  Signal->Prerequisites[0].AllOf[0].Choices.Num()==1&&!Signal->Prerequisites[0].AllOf[0].Choices[0].Selector.bHasSource);
 TestTrue(TEXT("Plain reprints inherit category and tagged ones retain their target"),Signal->ReprintSelectors.Num()==2&&
  Signal->ReprintSelectors[0].Category==Dnd5e::Category::CharacterOption&&Signal->ReprintSelectors[1].Category==Dnd5e::Category::Background);
 for (const auto& R:Read.Records)
 {
  if (R.bHasSupplementaryContent) { TestTrue(TEXT("Supplement attaches to the exact identity"),R.Identity.Category==Dnd5e::Category::CharacterOption&&R.Identity.SourceId==TEXT("SYN")&&R.Identity.Name==TEXT("Echo")); }
 }
 const auto Report=UDnd5eOptionLibrary::ReportOptionReferences(Catalog.Get(),*Signal);
 if (!TestTrue(TEXT("Both description links and the note are collected"),Report.bCollected&&Report.Resolutions.Num()==3)) { return false; }
 const auto& Links=Report.Resolutions;
 TestTrue(TEXT("Qualified creation reference selects the correct category"),Links[0].Status==EDnd5eOptionMatchStatus::Matched&&Links[0].Candidates.Num()==1&&Links[0].Candidates[0].Category==Dnd5e::Category::CharacterOption);
 TestTrue(TEXT("Unqualified link returns only creation candidates"),Links[1].Status==EDnd5eOptionMatchStatus::MissingSource&&Links[1].Candidates.Num()==2);
 TestTrue(TEXT("Prerequisite note retains a located feat link"),Links[2].ContentPath.StartsWith(TEXT("/Prerequisites/0/Note/"))&&Links[2].Status==EDnd5eOptionMatchStatus::Matched&&Links[2].Selector.Category==Dnd5e::Category::Feat);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 TestTrue(TEXT("Inventory also includes the species choice and both reprints"),UDnd5eOptionLibrary::CollectOptionReferences(*Signal,Refs,Issues)&&Refs.Num()==6);
 if (Signal->ReprintSelectors.IsEmpty()) { return false; }
 auto Broken=*Signal;Broken.ReprintSelectors.Last().Name.Reset();
 TestTrue(TEXT("A malformed late selector resets the entire inventory"),!UDnd5eOptionLibrary::CollectOptionReferences(Broken,Refs,Issues)&&Refs.IsEmpty()&&!Issues.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCreationValidationTest,"Dnd5e.Options.Creation.AtomicValidation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCreationValidationTest::RunTest(const FString& Parameters)
{
 TStrongObjectPtr<UDnd5eOptionCatalogObject> Catalog(NewObject<UDnd5eOptionCatalogObject>());
 const auto Good=UDnd5eJsonOptionLibrary::BuildCatalog(Catalog.Get(),{CreationDocument(TEXT(R"json({"charoption":[{"name":"One","source":"S","optionType":["SG"]}]})json"))});
 if (!TestTrue(TEXT("Initial creation catalog"),Good.Status==EDnd5eJsonReadStatus::Success&&Good.Records.Num()==1)) { return false; }
 for (const TCHAR* Fields:{TEXT(""),TEXT(",\"optionType\":\"SG\""),TEXT(",\"optionType\":[]"),TEXT(",\"optionType\":[\" \"]"),
  TEXT(",\"optionType\":[\"SG\"],\"prerequisite\":[{\"note\":\"Missing predicate\"}]"),
  TEXT(",\"optionType\":[\"SG\"],\"prerequisite\":[{\"level\":1,\"note\":true}]")})
 {
  const auto Doc=CreationDocument(FString::Printf(TEXT("{\"charoption\":[{\"name\":\"Two\",\"source\":\"S\"%s}]}"),Fields));
  const auto Read=UDnd5eJsonOptionLibrary::BuildCatalog(Catalog.Get(),{Doc});
  TestTrue(TEXT("Malformed option fails with a located diagnostic"),Read.Status==EDnd5eJsonReadStatus::Failure&&Read.Records.IsEmpty()&&!Read.Diagnostics.IsEmpty()&&Read.Diagnostics[0].JsonPointer.StartsWith(TEXT("/charoption/0")));
 }
 TArray<FDnd5eDiagnostic> Issues;auto Invalid=Good.Records;
 Invalid[0].CreationTypes.Reset();
 TestFalse(TEXT("Native catalog also requires creation types"),Catalog->ReplaceRecords(Invalid,Issues));
 Invalid=Good.Records;
 auto& Group=Invalid[0].Prerequisites.AddDefaulted_GetRef();Group.AllOf.AddDefaulted();Group.Note.AddDefaulted();
 TestFalse(TEXT("Native catalog rejects malformed note Content"),Catalog->ReplaceRecords(Invalid,Issues));
 FDnd5eCharacterOption Unchanged;
 TestTrue(TEXT("Failed replacements preserve the previous record"),Catalog->TryGetRecord(Good.Records[0].Header.RecordId,Unchanged)&&Unchanged.CreationTypes.Num()==1);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCreationFileTest,"Dnd5e.Options.Creation.LocalFileSelection",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCreationFileTest::RunTest(const FString& Parameters)
{
 const FString Root=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/OptionFixtures"),FGuid::NewGuid().ToString()));
 if (!IFileManager::Get().MakeDirectory(*Root,true)) { AddError(TEXT("Unable to create option fixture folder."));return false; }
 ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*Root,false,true); };
 const auto Save=[&](const TCHAR* Path,const TCHAR* Value){return FFileHelper::SaveStringToFile(Value,*FPaths::Combine(Root,Path));};
 TStrongObjectPtr<UDnd5eOptionCatalogObject> Catalog(NewObject<UDnd5eOptionCatalogObject>());
 const auto Load=[&](bool bExtra){return UDnd5eJsonOptionLibrary::LoadCatalog(Catalog.Get(),Root,TEXT("fixture"),bExtra).Status;};
 if (!Save(TEXT("charcreationoptions.json"),TEXT(R"json({"charoption":[{"name":"Story","source":"S","optionType":["RF:B"]}]})json"))) { return false; }
 TestTrue(TEXT("Creation-only folder loads independently"),Load(false)==EDnd5eJsonReadStatus::Success&&Catalog->GetRecordCount()==1);
 TestTrue(TEXT("Requested missing supplement fails without replacing the snapshot"),Load(true)==EDnd5eJsonReadStatus::Failure&&Catalog->GetRecordCount()==1);
 if (!Save(TEXT("fluff-charcreationoptions.json"),TEXT(R"json({"charoptionFluff":[{"name":"Story","source":"S","entries":["Example."]}]})json"))) { return false; }
 TestTrue(TEXT("Matching creation supplement loads"),Load(true)==EDnd5eJsonReadStatus::Success&&Catalog->GetRecordCount()==1);
 if (!IFileManager::Get().Delete(*FPaths::Combine(Root,TEXT("charcreationoptions.json")))||
     !IFileManager::Get().Delete(*FPaths::Combine(Root,TEXT("fluff-charcreationoptions.json")))||
     !Save(TEXT("feats.json"),TEXT(R"json({"feat":[{"name":"Example","source":"S"}]})json"))||
     !Save(TEXT("optionalfeatures.json"),TEXT(R"json({"optionalfeature":[]})json"))) { return false; }
 TestTrue(TEXT("An existing two-file root remains usable"),Load(false)==EDnd5eJsonReadStatus::Success&&Catalog->GetRecordCount()==1);
 if (!Save(TEXT("charcreationoptions.json"),TEXT("{broken"))) { return false; }
 TestTrue(TEXT("Present malformed creation file aborts mixed load"),Load(false)==EDnd5eJsonReadStatus::Failure&&Catalog->GetRecordCount()==1);
 return !HasAnyErrors();
}
#endif
