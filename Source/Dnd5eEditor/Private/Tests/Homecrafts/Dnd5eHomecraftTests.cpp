// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dnd5eHomecraftFixtures.h"
#include "Homecrafts/Dnd5eHomecraftLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eHomecraftImportTest,"Dnd5e.Homecrafts.Reader.MeasurementsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eHomecraftImportTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eHomecraftFixtures;
 using Status=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("homecraft-test");
 TStrongObjectPtr<UDnd5eHomecraftCatalogObject> C(NewObject<UDnd5eHomecraftCatalogObject>());
 const auto Result=UDnd5eJsonHomecraftLibrary::BuildCatalog(C.Get(),{Later(),First()});
 if (!TestTrue(TEXT("Order-independent joins"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==2&&
     Result.SupplementsAttached==1&&Result.UnmatchedSupplements==0&&Result.Diagnostics.IsEmpty())) { return false; }
 const auto& R=Result.Records[0];
 if (!TestTrue(TEXT("Named hooks and width only"),R.Hooks.Num()==1&&R.Hooks[0].Name==TEXT("Trim")&&R.Hooks[0].Millimeters.Num()==2&&
     R.Hooks[0].Millimeters[0]==3.75&&R.Sizes.Num()==1&&R.Sizes[0].Width.Millimeters==130&&R.Sizes[0].Height.Millimeters==0)) { return false; }
 TestTrue(TEXT("Anonymous hook list"),Result.Records[1].Hooks.Num()==1&&Result.Records[1].Hooks[0].Name.IsEmpty());
 TestTrue(TEXT("Filter by level and namespace"),C->QueryIds(NS,EDnd5eHomecraftLevel::Intermediate).Num()==1&&
  C->QueryIds(TEXT("other"),EDnd5eHomecraftLevel::Unspecified).IsEmpty());
 TArray<FDnd5eContentReferenceOccurrence> Links;
 TArray<FDnd5eDiagnostic> Issues;
 TestTrue(TEXT("Related selectors"),UDnd5eHomecraftLibrary::CollectHomecraftReferences(R,Links,Issues)&&Links.Num()==3&&Links[2].Reference.bHasTargetRecordId&&Links[2].Reference.TargetRecordId==Result.Records[1].Header.RecordId&&
  Links[0].Reference.TargetSelector.Category==Dnd5e::Category::Item&&Links[1].Reference.TargetSelector.Category==Dnd5e::Category::Creature);
 auto Selector=R.Identity;
 TArray<FDnd5eRecordId> Candidates;
 TestTrue(TEXT("Qualified lookup"),C->MatchSelector(NS,Selector,Candidates)==Status::Matched&&Candidates.Num()==1);
 Selector.bHasSource=false;
 Selector.SourceId.Reset();
 TestTrue(TEXT("Missing publication"),C->MatchSelector(NS,Selector,Candidates)==Status::MissingSource&&Candidates.Num()==1);
 const auto Plain=FDnd5eJsonHomecraftReader::ReadDocuments({First()});
 TestTrue(TEXT("Optional background"),Plain.Records.Num()==2&&!Plain.Records[0].bHasSupplementaryContent);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eHomecraftFailureTest,"Dnd5e.Homecrafts.Reader.FailuresAndRetention",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eHomecraftFailureTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eHomecraftFixtures;
 TStrongObjectPtr<UDnd5eHomecraftCatalogObject> C(NewObject<UDnd5eHomecraftCatalogObject>());
 const auto Good=UDnd5eJsonHomecraftLibrary::BuildCatalog(C.Get(),{First()});
 if (!TestEqual(TEXT("Baseline"),Good.Records.Num(),2)) { return false; }
 const auto Reject=[&](const TCHAR* From,const TCHAR* To)
 {
  auto Broken=First();
  TestTrue(TEXT("Fixture changed"),Broken.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive)>0);
  const auto Bad=UDnd5eJsonHomecraftLibrary::BuildCatalog(C.Get(),{Broken});
  TestTrue(From,Bad.Status==EDnd5eJsonReadStatus::Failure&&Bad.Records.IsEmpty()&&!Bad.Diagnostics.IsEmpty()&&
   !Bad.Diagnostics.Last().JsonPointer.IsEmpty()&&C->GetRecordCount()==2);
 };
 Reject(TEXT("3.75"),TEXT("0"));
 Reject(TEXT("3.75"),TEXT("-2"));
 Reject(TEXT("[5]"),TEXT("[]"));
 Reject(TEXT("130"),TEXT("-1"));
 Reject(TEXT("\"I\""),TEXT("\"Z\""));
 Reject(TEXT("Mist|SYN"),TEXT("Mist"));
 Reject(TEXT("[\"Fasten off.\"]"),TEXT("[]"));
 Reject(TEXT("Stone"),TEXT("Cloud"));
 auto Extra=First();
 Extra.JsonText.ReplaceInline(TEXT("\"level\":\"I\""),TEXT("\"level\":\"I\",\"extra\":true"));
 const auto Kept=FDnd5eJsonHomecraftReader::ReadDocuments({Extra});
 TestTrue(TEXT("Extension retained"),Kept.Records.Num()==2&&Kept.Records[0].PreservedFields.Num()==1&&!Kept.Diagnostics.IsEmpty());
 TArray<FDnd5eDiagnostic> Issues;
 auto Records=Good.Records;
 Records[0].Hooks[0].Millimeters[0]=0;
 TestFalse(TEXT("Reject invalid hook"),C->ReplaceRecords(Records,Issues));
 Records=Good.Records;
 Records[0].RelatedItems[0].Category=Dnd5e::Category::Spell;
 TestFalse(TEXT("Reject mismatched link"),C->ReplaceRecords(Records,Issues));
 TestEqual(TEXT("Atomic catalog"),C->GetRecordCount(),2);
 return !HasAnyErrors();
}
#endif
