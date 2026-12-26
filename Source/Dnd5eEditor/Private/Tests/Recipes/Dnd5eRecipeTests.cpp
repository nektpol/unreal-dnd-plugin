// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dnd5eRecipeFixtures.h"
#include "Recipes/Dnd5eRecipeLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRecipeImportTest,"Dnd5e.Recipes.Reader.QuantitiesAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRecipeImportTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eRecipeFixtures;
 using Status=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("recipe-test");
 TStrongObjectPtr<UDnd5eRecipeCatalogObject> C(NewObject<UDnd5eRecipeCatalogObject>());
 const auto Result=UDnd5eJsonRecipeLibrary::BuildCatalog(C.Get(),{Later(),First()});
 if (!TestTrue(TEXT("Order-independent joins"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==2&&
     Result.SupplementsAttached==2&&Result.UnmatchedSupplements==0&&Result.Diagnostics.IsEmpty())) { return false; }
 const auto& R=Result.Records[0];
 if (!TestTrue(TEXT("Loose, grouped and loose in order"),R.Ingredients.Num()==3&&R.Ingredients[0].Heading.IsEmpty()&&
     R.Ingredients[1].Lines.Num()==2&&!R.Ingredients[1].Heading.IsEmpty()&&R.Ingredients.Last().Heading.IsEmpty())) { return false; }
 const auto& L=R.Ingredients[1].Lines[0];
 TestTrue(TEXT("Raw amounts and template survive expansion"),L.Amounts.Num()==2&&L.Amounts[0].Decimal==1.5&&
  L.Amounts[1].SourceLiteral==TEXT("1.25")&&L.SourceText.Contains(TEXT("{@unit ")));
 TestEqual(TEXT("Fraction and plural"),Dnd5eBrowserText::FormatInlines(L.Display),FString(TEXT("1\u00bd cups of meal and 2 pears")));
 TestTrue(TEXT("Servings and yields coexist"),R.Serves.Minimum==2&&R.Serves.Maximum==4&&R.Makes==TEXT("6")&&Result.Records[1].Serves.Exact==1);
 TestTrue(TEXT("Copy and metadata"),R.Header.Provenance.Num()==3&&R.SupplementaryTextHint==EDnd5eDataAvailability::Present&&
  R.Aliases.Num()==1&&R.DishTypes.Num()==1&&R.AllergenGroups.Num()==1&&R.MiscTags.Num()==1);
 TestTrue(TEXT("Catalog scope"),C->QueryIds(NS,EDnd5eRecipeDiet::Vegan).Num()==1&&C->QueryIds(TEXT("other"),EDnd5eRecipeDiet::Unspecified).IsEmpty());
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Ingredient reference path"),UDnd5eRecipeLibrary::CollectRecipeReferences(R,Links,Issues)&&Links.Num()==1&&
     Links[0].ContentPath.StartsWith(TEXT("/Ingredients/2/Lines/0/Display/")))) { return false; }
 TArray<FDnd5eRecordId> Candidates;FDnd5eRecipeRecord Target;auto Ref=Links[0].Reference;
 TestTrue(TEXT("Qualified lookup"),Ref.bHasTargetRecordId&&C->ResolveReference(NS,Ref,Target,Candidates)==Status::Matched&&Target.Identity.Name==TEXT("Red drizzle"));
 TestTrue(TEXT("Scope isolation"),C->ResolveReference(TEXT("other"),Ref,Target,Candidates)==Status::InvalidInput&&Target.Identity.Name.IsEmpty());
 Ref.bHasTargetRecordId=false;Ref.TargetSelector.bHasSource=false;Ref.TargetSelector.SourceId.Reset();
 TestTrue(TEXT("No inferred source"),C->ResolveReference(NS,Ref,Target,Candidates)==Status::MissingSource&&Candidates.Num()==1&&Target.Identity.Name.IsEmpty());
 Ref.TargetSelector.Category=Dnd5e::Category::Spell;
 TestTrue(TEXT("Category isolation"),C->ResolveReference(NS,Ref,Target,Candidates)==Status::UnsupportedCategory&&Candidates.IsEmpty());
 const auto Slots=FDnd5eJsonRecipeReader::ReadDocuments({Doc(TEXT(R"json({"recipe":[{"name":"Sample","source":"SYN",
  "ingredients":[{"type":"ingredient","entry":"{=amount1/cxt} {=amount2/x} {=amount3/v} {=amount4/v} {=amount5/v}",
  "amount1":2.1,"amount2":3,"amount3":0.33,"amount4":1.67,"amount5":0.125}],"instructions":["Mix."]}]})json"))});
 if (TestTrue(TEXT("All five slots"),Slots.Records.Num()==1))
 {
  const auto& Line=Slots.Records[0].Ingredients[0].Lines[0];
  TestEqual(TEXT("Compound modifiers and fractions"),Dnd5eBrowserText::FormatInlines(Line.Display),FString(TEXT("Three three \u2153 1\u2154 \u215b")));
 }
 auto NoPage=First();NoPage.JsonText.ReplaceInline(TEXT("\"page\":7"),TEXT("\"page\":0"));
 const auto Zero=FDnd5eJsonRecipeReader::ReadDocuments({NoPage});
 TestTrue(TEXT("No invented section citation"),Zero.Records.Num()==2&&Zero.Diagnostics.Num()==1&&
  Zero.Diagnostics[0].Code==TEXT("Dnd5e.Recipes.UnspecifiedPage")&&Zero.Records[0].Ingredients[1].Metadata.Page.Kind==EDnd5ePageReferenceKind::Unspecified);
 const auto Address=FDnd5eJsonRecipeReader::ReadDocuments({Doc(TEXT(R"json({"recipe":[{"name":"Sample","source":"SYN",
  "ingredients":["{@link kitchen.example}"],"instructions":["Mix."]}]})json"))});
 if (TestTrue(TEXT("Bare host supported"),Address.Records.Num()==1&&Address.Diagnostics.IsEmpty()))
 {
  FDnd5eExternalLinkContent Link;
  const auto& Display=Address.Records[0].Ingredients[0].Lines[0].Display;
  TestTrue(TEXT("Preserve link evidence and readable label"),Display.Num()==1&&UDnd5eContentLibrary::TryGetExternalLink(Display[0],Link)&&
   Link.Url==TEXT("http://kitchen.example")&&Link.SourceReference==TEXT("{@link kitchen.example}")&&
   Dnd5eBrowserText::FormatInlines(Link.Display)==TEXT("kitchen.example"));
 }
 const auto Plain=FDnd5eJsonRecipeReader::ReadDocuments({First()});
 TestTrue(TEXT("Primary only"),Plain.Records.Num()==2&&!Plain.Records[0].bHasSupplementaryContent&&Plain.SupplementsAttached==0);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRecipeFailureTest,"Dnd5e.Recipes.Reader.FailuresAndRetention",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRecipeFailureTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eRecipeFixtures;
 TStrongObjectPtr<UDnd5eRecipeCatalogObject> C(NewObject<UDnd5eRecipeCatalogObject>());
 const auto Good=UDnd5eJsonRecipeLibrary::BuildCatalog(C.Get(),{First()});
 if (!TestEqual(TEXT("Baseline"),Good.Records.Num(),2)) { return false; }
 const auto Reject=[&](const TCHAR* From,const TCHAR* To)
 {
  auto Broken=First();
  TestTrue(TEXT("Fixture changed"),Broken.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive)>0);
  const auto Bad=UDnd5eJsonRecipeLibrary::BuildCatalog(C.Get(),{Broken});
  TestTrue(From,Bad.Status==EDnd5eJsonReadStatus::Failure&&Bad.Records.IsEmpty()&&!Bad.Diagnostics.IsEmpty()&&
   !Bad.Diagnostics.Last().JsonPointer.IsEmpty()&&C->GetRecordCount()==2);
 };
 Reject(TEXT("amount1/v"),TEXT("amount4/v"));
 Reject(TEXT("amount1/v"),TEXT("amount1/unknown"));
 Reject(TEXT("amount2\":"),TEXT("amount3\":"));
 Reject(TEXT("1.25"),TEXT("-1"));
 Reject(TEXT("\"page\":7"),TEXT("\"page\":-1"));
 Reject(TEXT("|pear|pears"),TEXT("|pear"));
 Reject(TEXT("\"max\":4"),TEXT("\"max\":1"));
 Reject(TEXT("\"exact\":1"),TEXT("\"min\":1,\"exact\":2"));
 Reject(TEXT("\"V\""),TEXT("\"unknown\""));
 Reject(TEXT("[\"Water\"]"),TEXT("[]"));
 Reject(TEXT("[\"Mix.\"]"),TEXT("[]"));
 auto Cycle=Later();Cycle.JsonText.ReplaceInline(TEXT("\"_copy\":{\"name\":\"Red drizzle\""),TEXT("\"_copy\":{\"name\":\"Moss cakes\""));
 const auto Broken=UDnd5eJsonRecipeLibrary::BuildCatalog(C.Get(),{First(),Cycle});
 TestTrue(TEXT("Cycle rejected"),Broken.Status==EDnd5eJsonReadStatus::Failure&&C->GetRecordCount()==2);
 auto Extra=First();Extra.JsonText.ReplaceInline(TEXT("\"amount1\":0.5"),TEXT("\"amount1\":0.5,\"amount2\":8"));
 Extra.JsonText.ReplaceInline(TEXT("\"makes\":6"),TEXT("\"extra\":true,\"makes\":6"));
 const auto Kept=FDnd5eJsonRecipeReader::ReadDocuments({Extra});
 TestTrue(TEXT("Unused amount and extension preserved"),Kept.Records.Num()==2&&Kept.Diagnostics.Num()==2&&
  Kept.Records[0].PreservedFields.Num()==1&&Kept.Records[0].Ingredients[1].Lines[1].Amounts.Num()==2);
 TArray<FDnd5eDiagnostic> Issues;auto Records=Good.Records;
 Records[0].Serves.Exact=2;
 TestFalse(TEXT("Reject inconsistent servings"),C->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].Equipment[0].Amounts[0].Integer=0;
 TestFalse(TEXT("Reject invalid equipment amount"),C->ReplaceRecords(Records,Issues));
 TestFalse(TEXT("Reject duplicates"),C->ReplaceRecords({Good.Records[0],Good.Records[0]},Issues));
 TestEqual(TEXT("Atomic catalog"),C->GetRecordCount(),2);
 return !HasAnyErrors();
}
#endif
