// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Dnd5eVolumeFixtures.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Readers/Spells/Dnd5eJsonSpellReader.h"
#include "Readers/Volume/Dnd5eJsonVolumeReader.h"
#include "Dnd5eTags.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Volume/Dnd5eVolumeLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVolumeReaderTest,"Dnd5e.Volume.Reader.ChaptersAndLinks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)

bool FDnd5eVolumeReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVolumeFixtures;
 TStrongObjectPtr<UDnd5eVolumeCatalogObject> Catalog(NewObject<UDnd5eVolumeCatalogObject>());
 const auto In=Documents();
 const auto Result=UDnd5eJsonVolumeLibrary::BuildCatalog(Catalog.Get(),In);
 for (const auto& D:Result.Diagnostics) { AddInfo(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 if (!TestTrue(TEXT("Index and body join"),Result.Status==EDnd5eJsonReadStatus::Success&&Catalog->GetRecordCount()==2)) { return false; }
 FDnd5eRecordId Book,Adventure;
 if (!TestTrue(TEXT("Same document code can appear in both kinds"),Catalog->FindDocument(TEXT("fixture"),Dnd5e::Document::Kind::Book,TEXT("note"),Book)&&
      Catalog->FindDocument(TEXT("fixture"),Dnd5e::Document::Kind::Adventure,TEXT("Note"),Adventure)&&Book!=Adventure)) { return false; }
 FDnd5eVolumeChapter C;
 if (!TestTrue(TEXT("Chapter contains two maps and headings"),Catalog->TryGetChapter(Book,0,C)&&C.Images.Num()==2&&C.Headings.Num()==2)) { return false; }
 TestTrue(TEXT("Repeated heading occurrence"),C.Headings[0].Node>=0&&C.Headings[1].Node>C.Headings[0].Node);
 FDnd5eVolumeRegion Region;
 TestTrue(TEXT("Map geometry"),UDnd5eVolumeLibrary::HitTestVolumeMap(C.Images[0],FVector2D(20,20),Region)&&Region.Area==TEXT("L2")&&
  C.Images[0].GridScale==1.5);
 TestTrue(TEXT("Miss clears output"),!UDnd5eVolumeLibrary::HitTestVolumeMap(C.Images[0],FVector2D(90,60),Region)&&Region.Area.IsEmpty());
 FDnd5eVolumeLocation Hit,Other,Third;
 TestTrue(TEXT("Case-sensitive exact anchors"),Catalog->FindArea(Book,TEXT("here"),Hit)&&Catalog->FindArea(Book,TEXT("Here"),Other)&&Hit.NodeIndex!=Other.NodeIndex);
 TestFalse(TEXT("Ambiguous folded anchor"),Catalog->FindArea(Book,TEXT("HERE"),Other));
 TestTrue(TEXT("Map parent and transforms"),Catalog->FindMapParent(Book,0,1,Hit)&&Hit.ImageIndex==0&&C.Images[1].ScaleX==1.2);
 TestTrue(TEXT("Name and passage text are searchable"),Catalog->SearchChapters(Book,TEXT("quiet"),10).Num()==1);
 if (!TestTrue(TEXT("Document and area references"),C.Links.Num()==2&&
    Catalog->FollowLink(Book,C.Links[0],Hit)&&Hit.ChapterIndex==1&&
    Catalog->FollowLink(Book,C.Links[1],Other)&&Other.RecordId==Adventure)) { return false; }
 FDnd5eVolumeChapter A;
 TestTrue(TEXT("Cross-volume return targets the second duplicate heading"),Catalog->TryGetChapter(Adventure,0,A)&&A.Links.Num()==1&&
  Catalog->FollowLink(Adventure,A.Links[0],Third)&&Third.RecordId==Book&&Third.NodeIndex==C.Headings[1].Node);
 TArray<TArray<FDnd5eJsonDocument>> Invalid;
 Invalid.Emplace_GetRef(In).RemoveAt(2);
 Invalid.Emplace_GetRef(In)[2].JsonText.ReplaceInline(TEXT("map/site.webp"),TEXT("../site.webp"));
 Invalid.Emplace_GetRef(In)[2].JsonText.ReplaceInline(TEXT("id\":\"Here"),TEXT("id\":\"here"));
 Invalid.Emplace_GetRef(In)[2].JsonText.ReplaceInline(TEXT("\"source\":\"SYN\""),TEXT("\"source\":\"WRONG\""));
 Invalid.Emplace_GetRef(In).Add(In[2]);
 for (const auto& B:Invalid)
 {
  const auto Bad=UDnd5eJsonVolumeLibrary::BuildCatalog(Catalog.Get(),B);
  TestTrue(TEXT("Malformed batch leaves the published catalog usable"),Bad.Status==EDnd5eJsonReadStatus::Failure&&
   Bad.Records.IsEmpty()&&!Bad.Diagnostics.IsEmpty()&&Catalog->FindArea(Book,TEXT("l2"),Hit));
 }
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVolumeRecoveredHeadingsTest,"Dnd5e.Volume.Reader.RecoveredHeadings",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVolumeRecoveredHeadingsTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVolumeFixtures;
 const TArray<FDnd5eJsonDocument> In={
  Doc(TEXT("books.json"),TEXT(R"json({"book":[{"name":"Journal","id":"journal","source":"SYN","group":"supplement",
   "cover":{"type":"internal","path":"covers/a.webp"},"published":"2020-01-01",
   "contents":[{"name":"Field Notes","headers":["The Moor\u2013Road. ","Trail Plan","Class: Invented Role","Later Chapter","Ambiguous.","Invented Ancestry","Monsters (A-G)"]},
    {"name":"Insert","headers":["Inside Heading","Missing Section"]},{"name":"Later Chapter"}]}]})json")),
  Doc(TEXT("adventures.json"),TEXT(R"json({"adventure":[{"name":"Short Adventure","id":"short","source":"SYN","group":"supplement",
   "cover":{"type":"internal","path":"covers/b.webp"},"published":"2020-01-02","level":{"start":1,"end":2},
   "contents":[{"name":"Inside"}]}]})json")),
  Doc(TEXT("book/book-journal.json"),TEXT(R"json({"bookData":[{"id":"journal","source":"SYN","data":[
   {"type":"section","id":"a","name":"Field Notes","entries":[
    {"type":"entries","name":"The Moor-Road","id":"road","entries":["A road."]},
    {"type":"image","imageType":"map","title":"Trail Plan (Player Map)","id":"map","width":100,"height":70,
     "href":{"type":"internal","path":"map/trail.webp"}},
    {"type":"statblock","tag":"class","name":"Invented Role","source":"SYN"},
    {"type":"entries","name":"Ambiguous","entries":["First."]},{"type":"entries","name":"Ambiguous","entries":["Second."]},
    "{@race Invented Ancestry|SYN} opens this paragraph.",
    {"type":"statblock","tag":"creature","name":"Cave Thing","source":"SYN"}
   ]},
   {"type":"section","id":"b","name":"Insert","entries":["{@note See {@adventure the insert|short}.}"]},
   {"type":"section","id":"c","name":"Later Chapter","entries":["A chapter."]}
  ]}]})json")),
  Doc(TEXT("adventure/adventure-short.json"),TEXT(R"json({"adventureData":[{"id":"short","source":"SYN","data":[
   {"type":"section","id":"d","name":"Inside","entries":[{"type":"entries","id":"inside","name":"Inside Heading","entries":["A passage."]}]}
  ]}]})json"))
 };
 TStrongObjectPtr<UDnd5eVolumeCatalogObject> Catalog(NewObject<UDnd5eVolumeCatalogObject>());
 const auto Result=UDnd5eJsonVolumeLibrary::BuildCatalog(Catalog.Get(),In);
 for (const auto& Diagnostic:Result.Diagnostics) { AddInfo(Diagnostic.JsonPointer+TEXT(" ")+Diagnostic.Message); }
 FDnd5eRecordId Book,Adventure;
 if (!TestTrue(TEXT("Fixture volumes load"),Result.Status==EDnd5eJsonReadStatus::Success&&
     Catalog->FindDocument(TEXT("fixture"),Dnd5e::Document::Kind::Book,TEXT("journal"),Book)&&
     Catalog->FindDocument(TEXT("fixture"),Dnd5e::Document::Kind::Adventure,TEXT("short"),Adventure))) { return false; }
 FDnd5eVolumeLocation Destination;
 TestTrue(TEXT("Punctuation variants locate the original node"),Catalog->FindIndexHeading(Book,0,0,Destination)&&
  Destination.RecordId==Book&&Destination.ChapterIndex==0&&Destination.NodeIndex==1);
 TestTrue(TEXT("A qualified map caption locates the actual image"),Catalog->FindIndexHeading(Book,0,1,Destination)&&
  Destination.ImageIndex==0&&Destination.ChapterIndex==0);
 TestTrue(TEXT("A class index entry locates a class statblock wrapper"),Catalog->FindIndexHeading(Book,0,2,Destination)&&
  Destination.RecordId==Book&&Destination.NodeIndex==4);
 TestTrue(TEXT("A later matching chapter can be opened"),Catalog->FindIndexHeading(Book,0,3,Destination)&&
  Destination.RecordId==Book&&Destination.ChapterIndex==2&&Destination.NodeIndex==0);
 TestFalse(TEXT("Ambiguous normalized headings have no target"),Catalog->FindIndexHeading(Book,0,4,Destination));
 TestTrue(TEXT("A lead reference locates the authored introduction"),Catalog->FindIndexHeading(Book,0,5,Destination)&&
  Destination.ChapterIndex==0&&Destination.NodeIndex==9);
 TestTrue(TEXT("An explicit alphabetical range finds its first stat block"),Catalog->FindIndexHeading(Book,0,6,Destination)&&
  Destination.ChapterIndex==0&&Destination.NodeIndex==10);
 TestTrue(TEXT("Redirected heading navigates to the linked publication"),Catalog->FindIndexHeading(Book,1,0,Destination)&&
  Destination.RecordId==Adventure&&Destination.ChapterIndex==0&&Destination.NodeIndex==1);
 TestTrue(TEXT("An unmatched heading clears the destination"),!Catalog->FindIndexHeading(Book,1,1,Destination)&&
  Destination.NodeIndex==INDEX_NONE&&Destination.RecordId.SourceKey.IsEmpty());
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eMarkupRecoveryTest,"Dnd5e.Volume.Reader.MarkupRecovery",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eMarkupRecoveryTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5e::Content;
 const auto Read=[&](const TCHAR* Text,TArray<FDnd5eInlineContent>& Inlines)
 {
  return FDnd5eJsonVolumeReader::ReadPassage(Text,TEXT("fixture"),TEXT("SYN"),TEXT("book/book-note.json"),TEXT("/entry"),Inlines);
 };
 const struct { const TCHAR* Source; const TCHAR* Expected; } Examples[]={
  {TEXT("{@area A3|a}"),TEXT("area A3")},
  {TEXT("{@area A3|a|u}"),TEXT("Area A3")},
  {TEXT("{@area The jetty|a|x}"),TEXT("The jetty")},
  {TEXT("{@comicH3 {@b Test}} {@s cancelled} {@u marked} {@kbd Ctrl}"),TEXT("Test cancelled marked Ctrl")},
  {TEXT("{@unit {=amount1/v}|leaf|leaves} {@unit 2|leaf|leaves}"),TEXT("leaf leaves")},
  {TEXT("{@ability str 9} {@savingThrow con -2}"),TEXT("9 (-1) con -2")},
  {TEXT("{@autodice 2d10+2} {@coinflip}"),TEXT("2d10+2 flip a coin")},
  {TEXT("{@style Label|small-caps;dnd-font} {@color X|ee1c25}"),TEXT("Label X")},
  {TEXT("{@variantrule Example|SYN|Short Label|SYN}"),TEXT("Short Label")},
  {TEXT("{@code a|b &lt;x&gt;} {@homebrew replacement|old text}"),TEXT("a|b <x> replacement")},
  {TEXT("{@creatureFluff Invented Scout|SYN|Scout lore} {@subclass Invented|Parent}"),TEXT("Scout lore Invented")},
  {TEXT("{@atk aw} {@color Hint|--demo-color} {@filter Browse|items|preserve}"),TEXT("Area Weapon Attack: Hint Browse")},
  {TEXT("{@book A journal|note|0} {@quickref A rule|SYN}"),TEXT("A journal A rule")}
 };
 for (const auto& Case:Examples)
 {
  TArray<FDnd5eInlineContent> Inlines;
  TestTrue(Case.Source,Read(Case.Source,Inlines));
  TestEqual(TEXT("Readable text"),Dnd5eBrowserText::FormatInlines(Inlines),FString(Case.Expected));
  TestFalse(TEXT("No literal markup fallback"),Inlines.ContainsByPredicate([](const auto& Value){return Value.Kind==Inline::Unsupported;}));
 }
 TArray<FDnd5eInlineContent> Inlines;
 if (TestTrue(TEXT("Saving throw carries an ability and modifier"),Read(TEXT("{@savingThrow con -2}"),Inlines)&&Inlines.Num()==1))
 {
  const auto* Roll=Inlines[0].Payload.GetPtr<FDnd5eAnnotationContent>();
  const auto* Value=Roll?Roll->Value.GetPtr<FDnd5eAbilityAnnotationValue>():nullptr;
  TestTrue(TEXT("Saving throw payload is typed"),Value&&Roll->Kind==Annotation::SavingThrow&&
    Value->Ability==Dnd5e::Ability::Constitution&&Value->Amount==-2);
 }
 if (TestTrue(TEXT("Bad area flags keep their source intact"),Read(TEXT("{@area A3|a|bad}"),Inlines)&&Inlines.Num()==1))
 {
  TestTrue(TEXT("Unsupported selector remains inspectable"),Inlines[0].Kind==Inline::Unsupported);
 }
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eSharedMarkupBlocksTest,"Dnd5e.Volume.Reader.SharedMarkupBlocks",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eSharedMarkupBlocksTest::RunTest(const FString& Parameters)
{
 FDnd5eJsonSpellReadRequest Request;
 Request.Context.DatasetNamespace=TEXT("fixture");
 Request.SpellIndex=0;
 Request.JsonText=TEXT(R"json({"spell":[{"name":"Invented Reference","source":"SYN","level":0,"school":"V",
  "time":[{"number":1,"unit":"action"}],"range":{"type":"point","distance":{"type":"self"}},
  "components":{"v":true},"duration":[{"type":"instant"}],"entries":[
   {"type":"gallery","images":[{"type":"image","href":{"type":"internal","path":"image/sample.webp"},"title":"Title"}]},
   {"type":"wrapper","wrappeds":[{"type":"flowchart","blocks":[{"type":"flowBlock","name":"First","entries":["First passage."]},
    {"type":"flowBlock","name":"Second","entries":[{"type":"inlineBlock","entries":["Second passage."]}]}]}]},
   {"type":"abilityGeneric","name":"Calculation","attributes":["str"],"entry":"Strength + 2"}
  ]}]})json");
 const auto Result=FDnd5eJsonSpellReader::ReadSpell(Request);
 for (const auto& Diagnostic:Result.Diagnostics) { AddInfo(Diagnostic.JsonPointer+TEXT(" ")+Diagnostic.Message); }
 if (!TestTrue(TEXT("Shared content preserves authored markup structure"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Spell.Description.Num()==3)) { return false; }
 const auto& Description=Result.Spell.Description;
 const auto* Gallery=Description[0].Payload.GetPtr<FDnd5eGalleryContent>();
 TestTrue(TEXT("Gallery contains typed image"),Gallery&&Gallery->Images.Num()==1&&Gallery->Images[0].Kind==Dnd5e::Content::Block::Image);
 const auto* Wrapper=Description[1].Payload.GetPtr<FDnd5eSectionContent>();
 const auto* Flow=Wrapper&&Wrapper->Blocks.Num()==1?Wrapper->Blocks[0].Payload.GetPtr<FDnd5eSectionContent>():nullptr;
 TestTrue(TEXT("Flow keeps both ordered children"),Flow&&Flow->Blocks.Num()==2&&Flow->Blocks[0].Metadata.SourceType==TEXT("flowBlock")&&
  Dnd5eBrowserText::FormatDescription(Description).ToString().Contains(TEXT("Second passage.")));
 TestTrue(TEXT("Generic ability expression preserves its text and source attributes"),
  Description[2].Metadata.AdditionalMetadataJson.Contains(TEXT("attributes"))&&
  Dnd5eBrowserText::FormatDescription(Description).ToString().Contains(TEXT("Strength + 2")));
 return !HasAnyErrors();
}

#endif
