// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Dnd5eVolumeFixtures.h"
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
#endif
