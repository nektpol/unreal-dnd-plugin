// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eDeckFixtures.h"
#include "Decks/Dnd5eDeckLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeckReaderTest,"Dnd5e.Decks.Reader.PublicationsAndSpreads",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeckReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eDeckFixtures;
 using Match=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("deck-test");
 TStrongObjectPtr<UDnd5eDeckCatalogObject> Catalog(NewObject<UDnd5eDeckCatalogObject>());
 const auto Result=UDnd5eJsonDeckLibrary::BuildCatalog(Catalog.Get(),{Copy(),Cards(),Decks()});
 if (!TestTrue(TEXT("Forward copy and membership"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==6&&Catalog->GetRecordCount()==6)) { return false; }
 const auto& Small=Result.Records[0];const auto& Sun=Result.Records[1];const auto& Other=Result.Records[2];
 const auto& Moon=Result.Records[3];const auto& Alt=Result.Records[4];const auto& Base=Result.Records[5];
 TestTrue(TEXT("Card IDs include set and source"),Sun.Header.RecordId!=Other.Header.RecordId&&Sun.Header.RecordId!=Alt.Header.RecordId&&
  Sun.Header.RecordId.SourceKey==TEXT("dnd5e:card:v1:sun|paper stars|dmg")&&UDnd5eDeckLibrary::GetCardSet(Other.Identity)==TEXT("Other Set"));
 TestTrue(TEXT("Unlisted and shared cards"),Catalog->FindContainingDecks(Other.Header.RecordId).IsEmpty()&&Catalog->FindContainingDecks(Sun.Header.RecordId).Num()==2);
 TestTrue(TEXT("Zero rank, aliases, art"),Sun.Value==0&&Other.Value==-1&&Sun.Header.Aliases.Contains(TEXT("Sol"))&&Moon.Back.Kind.IsValid()&&!Sun.Back.Kind.IsValid());
 TestTrue(TEXT("Unknown primary key retained"),Alt.PreservedFields.Num()==1&&Alt.PreservedFields[0].Metadata.JsonPointer==TEXT("/card/3/extra")&&
  Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==TEXT("Dnd5e.Decks.PreservedDeclaration");}));
 TestTrue(TEXT("Scope and kind queries"),Catalog->QueryIds(NS,EDnd5eDeckKind::Deck).Num()==2&&Catalog->QueryIds(NS,EDnd5eDeckKind::Card).Num()==4&&
  Catalog->QueryIds(TEXT("other"),EDnd5eDeckKind::Unspecified).IsEmpty());
 TestTrue(TEXT("Ordered counts, repeats and format default"),Base.Cards.Num()==3&&UDnd5eDeckLibrary::CountCards(Base)==5&&Base.Cards[1].bReplacement&&
  Base.Cards[0].CardId==Sun.Header.RecordId&&Base.Cards[2].CardId==Sun.Header.RecordId&&Base.Cards[0].SourceUid==TEXT("Sun|Paper Stars"));
 TestTrue(TEXT("Preserve only requested source fields"),Small.Header.Provenance.Num()==2&&Small.Header.Provenance[0].Page.Number==4&&
  Small.Header.Provenance[0].Memberships.Num()==1&&Base.Header.Provenance[0].Memberships.Num()==2&&Small.ReprintSelectors.IsEmpty()&&Small.Back.Kind.IsValid());
 TestTrue(TEXT("Copy replacement and independent origins"),Small.Description.Num()==2&&Small.Description[1].Metadata.JsonPointer==TEXT("/deck/0/_copy/_mod/entries/items")&&
  Dnd5eBrowserText::FormatDescription(Small.Description).ToString().Contains(TEXT("Short list"))&&Dnd5eBrowserText::FormatDescription(Base.Description).ToString().Contains(TEXT("Full list")));
 TestTrue(TEXT("Spread links and separate outcomes"),Base.Spreads.Num()==1&&Base.Spreads[0].SeeAlso.Num()==1&&Base.Spreads[0].SeeAlso[0].ChapterIndex==0&&
  Base.Spreads[0].Outcomes.Num()==1&&Base.Spreads[0].Outcomes[0].AnchorId==TEXT("bb2")&&Base.Spreads[0].Positions.Num()==2&&
  Base.Spreads[0].Positions[0].Outcomes.Num()==1&&Base.Spreads[0].Positions[0].Outcomes[0].AnchorId==TEXT("aa1"));
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Collect content, slots, spread and reprint"),UDnd5eDeckLibrary::CollectDeckReferences(Base,Links,Issues)&&Links.Num()==8&&Issues.IsEmpty())) { return false; }
 TArray<FDnd5eRecordId> Candidates;FDnd5eDeckRecord Out;
 TestTrue(TEXT("Exact inline link and display"),Catalog->ResolveReference(NS,Links[0].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Sun.Header.RecordId&&
  Dnd5eBrowserText::FormatDescription(Base.Description).ToString().Contains(TEXT("a bright star")));
 TestTrue(TEXT("Omitted inline source scoped to set"),Catalog->ResolveReference(NS,Links[1].Reference,Out,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&!Candidates.Contains(Other.Header.RecordId)&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Defaulted membership resolves"),Catalog->ResolveReference(NS,Links[2].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Sun.Header.RecordId);
 TestTrue(TEXT("Nested reference paths"),Links[5].ContentPath==TEXT("/Spreads/0/Outcomes/0/Card")&&Links[6].ContentPath==TEXT("/Spreads/0/Positions/0/Outcomes/0/Card"));
 TestTrue(TEXT("Reprint resolves"),Catalog->ResolveReference(NS,Links[7].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Small.Header.RecordId);
 auto Bad=Links[0].Reference;Bad.TargetSelector=Other.Identity;
 TestTrue(TEXT("Mismatched set"),Catalog->ResolveReference(NS,Bad,Out,Candidates)==Match::InvalidInput&&Candidates.IsEmpty());
 TestTrue(TEXT("Other namespace"),Catalog->ResolveReference(TEXT("other"),Links[0].Reference,Out,Candidates)==Match::InvalidInput);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eDeckFailureTest,"Dnd5e.Decks.Reader.AtomicFailures",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eDeckFailureTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eDeckFixtures;
 TStrongObjectPtr<UDnd5eDeckCatalogObject> Catalog(NewObject<UDnd5eDeckCatalogObject>());
 const auto Good=UDnd5eJsonDeckLibrary::BuildCatalog(Catalog.Get(),{Decks(),Cards(),Copy()});
 if (!TestTrue(TEXT("Publish fixture"),Good.Records.Num()==6)) { return false; }
 const auto Reject=[&](int32 File,const TCHAR* Before,const TCHAR* After,const TCHAR* Path)
 {
  TArray<FDnd5eJsonDocument> Documents={Decks(),Cards(),Copy()};auto& Bad=Documents[File];
  Bad.JsonText.ReplaceInline(Before,After,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonDeckLibrary::BuildCatalog(Catalog.Get(),Documents);
  TestTrue(Path,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==Bad.Context.RelativeFilePath&&D.JsonPointer.StartsWith(Path);}));
 };
 Reject(0,TEXT("\"count\":3"),TEXT("\"count\":0"),TEXT("/deck/0/cards/0/count"));
 Reject(0,TEXT("\"replacement\":true"),TEXT("\"replacement\":1"),TEXT("/deck/0/cards/1/replacement"));
 Reject(0,TEXT("\"uid\":\"Sun|Paper Stars\""),TEXT("\"uid\":\"Sun\""),TEXT("/deck/0/cards/0/uid"));
 Reject(0,TEXT("\"uid\":\"Sun|Paper Stars\""),TEXT("\"uid\":\"Absent|Paper Stars\""),TEXT("/deck/0/cards/0"));
 Reject(0,TEXT("\"aa1\""),TEXT("123"),TEXT("/deck/0/spreads/0/positions/0/outcomes"));
 Reject(1,TEXT("\"value\":0"),TEXT("\"value\":-1"),TEXT("/card/0/value"));
 Reject(1,TEXT("\"set\":\"Other Set\""),TEXT("\"set\":\"Paper Stars\""),TEXT("/card/1"));
 Reject(1,TEXT("\"image\""),TEXT("\"paragraph\""),TEXT("/card/0/face"));
 Reject(2,TEXT("\"index\":1"),TEXT("\"index\":20"),TEXT("/deck/0/_copy"));
 Reject(2,TEXT("replaceArr"),TEXT("unknown"),TEXT("/deck/0/_copy/_mod"));
 Reject(2,TEXT("Paper Stars"),TEXT("Missing"),TEXT("/deck/0/_copy"));
 Reject(2,TEXT("Paper Stars"),TEXT("Small Stars"),TEXT("/deck/0/_copy"));
 auto Records=Good.Records;TArray<FDnd5eDiagnostic> Issues;
 Records[0].Cards[0].CardId=Records[2].Header.RecordId;
 TestFalse(TEXT("Selector and ID disagree"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].Cards[0].Count=MAX_int32;
 TestFalse(TEXT("Count overflow"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[0].Spreads[0].Outcomes[0].Card=Records[2].Identity;
 TestFalse(TEXT("Outcome outside membership"),Catalog->ReplaceRecords(Records,Issues));
 Records=Good.Records;Records[1].Identity.Qualifier.Reset();
 TestFalse(TEXT("Card requires set"),Catalog->ReplaceRecords(Records,Issues));
 TestTrue(TEXT("Previous catalog and reverse links retained"),Catalog->GetRecordCount()==6&&Catalog->FindContainingDecks(Good.Records[1].Header.RecordId).Num()==2);
 return !HasAnyErrors();
}
#endif
