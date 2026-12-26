// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dnd5eLootFixtures.h"
#include "Loot/Dnd5eLootLibrary.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLootTest,"Dnd5e.Loot.Reader.RollAndRollback",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eLootTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eLootFixtures;
 using Kind=EDnd5eLootKind;
 TStrongObjectPtr<UDnd5eLootCatalogObject> Catalog(NewObject<UDnd5eLootCatalogObject>());
 const auto Loaded=UDnd5eJsonLootLibrary::BuildCatalog(Catalog.Get(),{First()});
 for (const auto& D:Loaded.Diagnostics) { AddInfo(D.JsonPointer+D.Message); }
 if (!TestEqual(TEXT("Distinct categories"),Loaded.Records.Num(),4)) { return false; }
 const FString NS=TEXT("loot-test");
 FDnd5eLootRecord R;
 FDnd5eLootRow Row;
 TestTrue(TEXT("CR inclusive"),Catalog->FindByChallenge(NS,TEXT("SYN"),Kind::Individual,4,R));
 TestTrue(TEXT("Boundary"),UDnd5eLootLibrary::FindLootRow(R,50,Row)&&Row.Coins.Num()==1&&Row.Coins[0].Amount.Multiplier==10);
 TestTrue(TEXT("Next interval"),UDnd5eLootLibrary::FindLootRow(R,51,Row)&&Row.Result.Minimum==51);
 TestTrue(TEXT("Reset outside table"),!UDnd5eLootLibrary::FindLootRow(R,101,Row)&&Row.Coins.IsEmpty());
 TestFalse(TEXT("CR excluded"),Catalog->FindByChallenge(NS,TEXT("SYN"),Kind::Individual,5,R));
 TestTrue(TEXT("Hoard"),Catalog->FindByChallenge(NS,TEXT("SYN"),Kind::Hoard,0,R)&&UDnd5eLootLibrary::FindLootRow(R,1,Row)&&Row.Grants.Num()==2&&Row.Grants[0].Amount.Modifier==-1);
 TestTrue(TEXT("Value"),Catalog->FindByType(NS,TEXT("SYN"),Kind::Gems,TEXT("50"),R)&&R.ValueGp==50);
 TestFalse(TEXT("No inferred source"),Catalog->FindByType(NS,TEXT(""),Kind::Gems,TEXT("50"),R));
 TestTrue(TEXT("Magic"),Catalog->FindByType(NS,TEXT("SYN"),Kind::MagicItems,TEXT("A"),R)&&UDnd5eLootLibrary::FindLootRow(R,100,Row));
 FDnd5eLootEntry Sub;
 TestTrue(TEXT("Nested roll"),UDnd5eLootLibrary::FindLootSubrow(Row,1,Sub)&&Sub.Maximum==1&&UDnd5eLootLibrary::FindLootSubrow(Row,6,Sub));
 TestFalse(TEXT("Nested overflow"),UDnd5eLootLibrary::FindLootSubrow(Row,7,Sub));
 TArray<FDnd5eDiagnostic> Issues;
 TArray<FDnd5eContentReferenceOccurrence> Links;
 TestTrue(TEXT("Label and choice targets"),UDnd5eLootLibrary::CollectLootReferences(R,Links,Issues)&&Links.Num()==3);
 for (const TCHAR* Replacement:{TEXT("49"),TEXT("51"),TEXT("101")})
 {
  auto Broken=First();
  Broken.JsonText.ReplaceInline(TEXT("50,"),*(FString(Replacement)+TEXT(",")));
  const auto Bad=UDnd5eJsonLootLibrary::BuildCatalog(Catalog.Get(),{Broken});
  TestTrue(TEXT("Broken ranges fail atomically"),Bad.Status==EDnd5eJsonReadStatus::Failure&&!Bad.Diagnostics.IsEmpty()&&Catalog->GetRecordCount()==4);
 }
 FDnd5eLootAmount Value;
 for (const TCHAR* Bad:{TEXT("1d6-2"),TEXT("1d0"),TEXT("999999999d10"),TEXT("2d6*0"),TEXT("1d6xyz")})
 { TestFalse(TEXT("Unsafe formula"),Dnd5e::Loot::ParseAmount(Bad,Value)); }
 return !HasAnyErrors();
}
#endif
