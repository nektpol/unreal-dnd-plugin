// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Dnd5eTags.h"

namespace
{
 FDnd5eJsonDocument Declaration(const FString& Fields)
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("declarations-test");D.Context.RelativeFilePath=TEXT("declarations.json");
  D.JsonText=TEXT("{\"class\":[{\"name\":\"Invented Conjurer\",\"source\":\"SYN\",")+Fields+TEXT("}]}");return D;
 }
 FDnd5eJsonDocument Complete()
 {
  auto D=Declaration(TEXT(R"json(
   "startingEquipment":{"additionalFromBackground":false,"default":["Choose authored equipment."],"entries":["An authored equipment note."],"goldAlternative":"{@dice 2d4|Starting gold}","defaultData":[
    {"_":["Invented blade|SYN",{"item":"Invented bolt|SYN","quantity":4}]},
    {"A":[{"equipmentTypes":["toolArtisan","instrumentMusical"]},{"value":500},{"special":"An authored keepsake","quantity":2}],"B":[{"equipmentType":"weaponSimple","quantity":2}]}]},
   "additionalSpells":[{"name":"Invented Formulae","ability":"int","resourceName":"Focus",
    "known":{"1":["Invented Flame|SYN#c",{"choose":""},{"choose":"level=1|class=Wizard","count":2},{"all":"level=0"}],
     "3":{"_":[{"choose":{"from":["Invented Light|SYN#c","Invented Echo"],"count":1}}]},
     "5":{"daily":{"1":["Invented Bolt|SYN","Invented Shield"],"1e":["Invented Mist|SYN"],"int":["Invented Return|SYN"]}},
     "7":{"rest":{"1":["Invented Path|SYN"]},"resource":{"2":["Invented Might|SYN"]}},
     "9":{"ritual":["Invented Sight|SYN"],"will":["Invented Spark|SYN"],"limited":{"2":["Invented Wish|SYN#3"]}}},
    "prepared":{"3":["Invented Aid|SYN"]},"expanded":{"s2":["Invented Door|SYN"]},"innate":{"_":["Invented Gift|SYN"]}}],
   "spellsKnownProgressionFixedByLevel":{"13":{"7":2},"11":{"6":1}},"spellsKnownProgressionFixedAllowLowerLevel":false,
   "otherSources":[{"source":"ALT","page":7}],"isReprinted":false
  )json"));
  D.JsonText.RemoveFromEnd(TEXT("]}"));D.JsonText+=TEXT(",{\"name\":\"Invented Copy\",\"source\":\"NEW\",\"_copy\":{\"name\":\"Invented Conjurer\",\"source\":\"SYN\",\"_preserve\":{\"otherSources\":true}}}]}");return D;
 }
 const FDnd5eSpellGrant* Find(const FDnd5eClassRecord& R,const FString& Uid)
 {
  if (R.AdditionalSpells.IsEmpty()) { return nullptr; }
  return R.AdditionalSpells[0].Grants.FindByPredicate([&Uid](const auto& G){return G.Spells.ContainsByPredicate([&Uid](const auto& V){return V.SourceUid==Uid;});});
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassDeclarationsTest,"Dnd5e.Classes.Declarations.CompleteMapping",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassDeclarationsTest::RunTest(const FString& Parameters)
{
 const auto Result=FDnd5eJsonClassReader::ReadDocuments({Complete()});
 if (!TestTrue(TEXT("All remaining declaration families read"),Result.Status==EDnd5eJsonReadStatus::Success))
 { for (const auto& D:Result.Diagnostics) { AddError(D.JsonPointer+TEXT(" ")+D.Message); } return false; }
 if (!TestEqual(TEXT("Original and copied declaration records are returned"),Result.Records.Num(),2)) { return false; }
 const auto& R=Result.Records[0];const auto& E=R.StartingEquipment;
 TestTrue(TEXT("Every fixture declaration has a dedicated model"),R.PreservedFields.IsEmpty()&&R.bHasStartingEquipment&&E.bHasAdditionalFromBackground&&!E.bAdditionalFromBackground);
 if (!TestTrue(TEXT("Unconditional bundles and alternative whole bundles stay separate"),E.Choices.Num()==2&&!E.Choices[0].bChoose&&E.Choices[0].Options.Num()==1&&E.Choices[0].Options[0].Items.Num()==2&&E.Choices[1].bChoose&&E.Choices[1].Options.Num()==2)) { return false; }
 TestTrue(TEXT("Items retain quantity and explicit publication"),E.Choices[0].Options[0].Items[1].Quantity==4&&E.Choices[0].Options[0].Items[1].Item.bHasSource&&E.Choices[0].Options[0].Items[1].Item.SourceId==TEXT("SYN"));
 const auto& Bundle=E.Choices[1].Options[0];
 TestTrue(TEXT("Equipment-category alternatives, copper values and special grants are typed"),Bundle.Items[0].EquipmentTypes.Num()==2&&Bundle.Items[1].Kind==EDnd5eEquipmentGrantKind::Money&&Bundle.Items[1].Money.Num()==1&&Bundle.Items[1].Money[0].Currency==EDnd5eCurrency::Copper&&Bundle.Items[1].Money[0].Amount.Integer==500&&Bundle.Items[2].SpecialText==TEXT("An authored keepsake")&&Bundle.Items[2].Quantity==2);
 FDnd5eAnnotationContent Gold;
 TestTrue(TEXT("Gold alternative reuses parsed dice annotations and explicit currency"),E.bHasGoldAlternative&&E.AlternativeCurrency==EDnd5eCurrency::Gold&&!E.GoldAlternative.IsEmpty()&&UDnd5eContentLibrary::TryGetAnnotation(E.GoldAlternative[0],Gold)&&Gold.Value.GetPtr<FDnd5eDiceExpression>()&&Gold.Value.GetPtr<FDnd5eDiceExpression>()->Expression==TEXT("2d4")&&!E.DefaultDescription.IsEmpty()&&!E.Entries.IsEmpty());
 const auto* Bolt=Find(R,TEXT("Invented Bolt|SYN"));const auto* Shield=Find(R,TEXT("Invented Shield"));const auto* Mist=Find(R,TEXT("Invented Mist|SYN"));const auto* Return=Find(R,TEXT("Invented Return|SYN"));
 TestTrue(TEXT("Daily spell lists preserve a shared pool and each-spell counts"),Bolt&&Shield&&Mist&&Bolt->Usage.GroupKey==Shield->Usage.GroupKey&&Bolt->Usage.bHasCount&&Bolt->Usage.Count==1&&!Bolt->Usage.bEach&&Mist->Usage.bEach&&Mist->Usage.GroupKey!=Bolt->Usage.GroupKey);
 TestTrue(TEXT("Ability-based uses remain modifiers rather than guessed numeric counts"),Return&&!Return->Usage.bHasCount&&Return->Usage.CountAbility==Dnd5e::Ability::Intelligence);
 const auto* Flame=Find(R,TEXT("Invented Flame|SYN#c"));const auto* Wish=Find(R,TEXT("Invented Wish|SYN#3"));
 TestTrue(TEXT("Explicit casting-level suffixes are distinct from UID source and unlock level"),Flame&&Wish&&Flame->Spells[0].bHasCastLevel&&Flame->Spells[0].CastLevel==0&&Flame->Spells[0].Selector.SourceId==TEXT("SYN")&&Wish->Spells[0].CastLevel==3&&Wish->Level==9);
 const auto* Door=Find(R,TEXT("Invented Door|SYN"));const auto* Gift=Find(R,TEXT("Invented Gift|SYN"));
 TestTrue(TEXT("Spell-level access and unconditional unlocks do not become class-level unlocks"),Door&&Gift&&Door->Mode==EDnd5eSpellGrantMode::Expanded&&Door->Unlock==EDnd5eSpellGrantUnlock::SpellLevel&&Door->Level==2&&Gift->Unlock==EDnd5eSpellGrantUnlock::Unspecified);
 const auto& Grants=R.AdditionalSpells[0].Grants;
 TestTrue(TEXT("An empty authored choose filter is a valid unconstrained choice"),Grants.ContainsByPredicate([](const auto& G){return G.Selection==EDnd5eSpellGrantSelection::Choose&&G.bHasFilter&&G.Filter.IsEmpty()&&G.Count==1&&G.Spells.IsEmpty();}));
 TestTrue(TEXT("All-matches filters remain distinct from counted selections"),Grants.ContainsByPredicate([](const auto& G){return G.Selection==EDnd5eSpellGrantSelection::All&&G.Count==0&&G.bHasFilter&&G.Filter==TEXT("level=0");}));
 const auto* Choice=Find(R,TEXT("Invented Echo"));
 TestTrue(TEXT("Explicit spell options retain omitted source and selection cardinality"),Choice&&Choice->Selection==EDnd5eSpellGrantSelection::Choose&&Choice->Count==1&&Choice->Spells.Num()==2&&!Choice->Spells[1].Selector.bHasSource);
 const auto* Might=Find(R,TEXT("Invented Might|SYN"));const auto* Path=Find(R,TEXT("Invented Path|SYN"));const auto* Sight=Find(R,TEXT("Invented Sight|SYN"));const auto* Spark=Find(R,TEXT("Invented Spark|SYN"));
 TestTrue(TEXT("Resource costs, rest uses, ritual and at-will routes retain distinct roles"),Might&&Path&&Sight&&Spark&&Might->Usage.Kind==EDnd5eSpellGrantUsageKind::Resource&&Might->Usage.Count==2&&Path->Usage.Kind==EDnd5eSpellGrantUsageKind::Rest&&Sight->Usage.Kind==EDnd5eSpellGrantUsageKind::Ritual&&Spark->Usage.Kind==EDnd5eSpellGrantUsageKind::AtWill);
 TestTrue(TEXT("Fixed known-spell matrices are sorted and retain both axes"),R.FixedKnownSpells.Num()==2&&R.FixedKnownSpells[0].Level==11&&R.FixedKnownSpells[0].SpellLevel==6&&R.FixedKnownSpells[1].Count==2&&R.bHasFixedSpellsAllowLowerLevel&&!R.bFixedSpellsAllowLowerLevel);
 TestTrue(TEXT("Publication citations retain their role and explicit false reprint flag"),R.OtherSources.Num()==1&&R.OtherSources[0].SourceId==TEXT("ALT")&&R.OtherSources[0].Page.Number==7&&R.bHasIsReprinted&&!R.bIsReprinted&&R.Header.Provenance[0].SourceId==TEXT("SYN"));
 const auto& Copy=Result.Records[1];
 TestTrue(TEXT("Copied grant and citation origins point to contributing source fields"),Copy.AdditionalSpells[0].Metadata.SourceId==TEXT("SYN")&&Copy.AdditionalSpells[0].Metadata.JsonPointer==TEXT("/class/0/additionalSpells/0")&&Copy.OtherSources.Num()==1&&Copy.OtherSources[0].JsonPointer==TEXT("/class/0/otherSources/0")&&Copy.Header.Provenance[0].SourceId==TEXT("NEW"));
 FDnd5eClassCatalog Catalog;TArray<FDnd5eDiagnostic> Issues;TestTrue(TEXT("Typed complete snapshot is accepted"),Catalog.ReplaceRecords(Result.Records,Issues));
 auto Invalid=Result.Records;Invalid[0].StartingEquipment.Choices[0].Options[0].Items[0].Quantity=0;
 TestTrue(TEXT("Invalid native equipment quantity cannot replace the catalog"),!Catalog.ReplaceRecords(Invalid,Issues)&&Catalog.GetRecordCount()==2);
 Invalid=Result.Records;const auto DuplicateCell=Invalid[0].FixedKnownSpells[0];Invalid[0].FixedKnownSpells.Add(DuplicateCell);
 TestTrue(TEXT("Duplicate native fixed-spell cells are rejected"),!Catalog.ReplaceRecords(Invalid,Issues));
 Invalid=Result.Records;Invalid[0].FixedKnownSpells[0].Level=MAX_int32;
 TestTrue(TEXT("Out-of-range native level fails before computing a matrix key"),!Catalog.ReplaceRecords(Invalid,Issues));
 Invalid=Result.Records;Invalid[0].AdditionalSpells[0].ResourceName.Reset();
 TestTrue(TEXT("Resource usage requires its declared resource"),!Catalog.ReplaceRecords(Invalid,Issues));
 Invalid=Result.Records;
 auto* Changed=Invalid[0].AdditionalSpells[0].Grants.FindByPredicate([](const auto& G){return G.Spells.ContainsByPredicate([](const auto& X){return X.SourceUid==TEXT("Invented Bolt|SYN");});});if (!TestNotNull(TEXT("The shared usage pool exists in the native snapshot"),Changed)) { return false; } Changed->Usage.Count=2;
 TestTrue(TEXT("Conflicting count values within one shared pool are rejected"),!Catalog.ReplaceRecords(Invalid,Issues));
 FDnd5eClassRecord Retrieved;Catalog.TryGetRecord(R.Header.RecordId,Retrieved);Retrieved.StartingEquipment.Choices[0].Options[0].Items[0].Quantity=99;Catalog.TryGetRecord(R.Header.RecordId,Retrieved);
 TestEqual(TEXT("Returned nested equipment remains an independent value copy"),Retrieved.StartingEquipment.Choices[0].Options[0].Items[0].Quantity,1);
 return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eClassDeclarationRejectTest,"Dnd5e.Classes.Declarations.Reject",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
void FDnd5eClassDeclarationRejectTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
 const TCHAR* Cases[]={TEXT("EquipmentType"),TEXT("MixedGrantKinds"),TEXT("ZeroQuantity"),TEXT("CurrencyQuantity"),TEXT("EmptyCategories"),TEXT("MixedBundles"),TEXT("BackgroundFlag"),TEXT("GoldType"),TEXT("ItemUid"),TEXT("EmptyBundle"),TEXT("NegativeMoney"),TEXT("UnknownEquipmentField"),TEXT("UnknownSpellMode"),TEXT("UnlockLevel"),TEXT("SlotLevel"),TEXT("UnknownUsage"),TEXT("CountExpression"),TEXT("ZeroUses"),TEXT("MissingResource"),TEXT("CastSuffix"),TEXT("SpellUid"),TEXT("MixedSelection"),TEXT("ExcessChoice"),TEXT("AmbiguousChoiceCount"),TEXT("GrantAbility"),TEXT("SpellListType"),TEXT("AllWithCount"),TEXT("EmptySpellOptions"),TEXT("FixedCount"),TEXT("FixedLevel"),TEXT("AllowLowerFlag"),TEXT("ReprintFlag"),TEXT("CitationSource"),TEXT("CitationPage")};
 for (const TCHAR* C:Cases) { Names.Add(C);Commands.Add(C); }
}
bool FDnd5eClassDeclarationRejectTest::RunTest(const FString& Parameters)
{
 const TMap<FString,FString> Cases={
  {TEXT("EquipmentType"),TEXT(R"("startingEquipment":[])")},
  {TEXT("MixedGrantKinds"),TEXT(R"("startingEquipment":{"defaultData":[{"_":[{"item":"Example|SYN","value":1}]}]})")},
  {TEXT("ZeroQuantity"),TEXT(R"("startingEquipment":{"defaultData":[{"_":[{"item":"Example|SYN","quantity":0}]}]})")},
  {TEXT("CurrencyQuantity"),TEXT(R"("startingEquipment":{"defaultData":[{"_":[{"value":1,"quantity":2}]}]})")},
  {TEXT("EmptyCategories"),TEXT(R"("startingEquipment":{"defaultData":[{"_":[{"equipmentTypes":[]}]}]})")},
  {TEXT("MixedBundles"),TEXT(R"("startingEquipment":{"defaultData":[{"_":["Example"],"a":["Example"]}]})")},
  {TEXT("BackgroundFlag"),TEXT(R"("startingEquipment":{"additionalFromBackground":1})")},
  {TEXT("GoldType"),TEXT(R"("startingEquipment":{"goldAlternative":false})")},
  {TEXT("ItemUid"),TEXT(R"("startingEquipment":{"defaultData":[{"_":["Item|SYN|extra"]}]})")},
  {TEXT("EmptyBundle"),TEXT(R"("startingEquipment":{"defaultData":[{"a":[]}]})")},
  {TEXT("NegativeMoney"),TEXT(R"("startingEquipment":{"defaultData":[{"_":[{"value":-1}]}]})")},
  {TEXT("UnknownEquipmentField"),TEXT(R"("startingEquipment":{"unknown":true})")},
  {TEXT("UnknownSpellMode"),TEXT(R"("additionalSpells":[{"unknown":{"1":["Example"]}}])")},
  {TEXT("UnlockLevel"),TEXT(R"("additionalSpells":[{"known":{"21":["Example"]}}])")},
  {TEXT("SlotLevel"),TEXT(R"("additionalSpells":[{"expanded":{"s10":["Example"]}}])")},
  {TEXT("UnknownUsage"),TEXT(R"("additionalSpells":[{"innate":{"1":{"hourly":["Example"]}}}])")},
  {TEXT("CountExpression"),TEXT(R"("additionalSpells":[{"innate":{"1":{"daily":{"unknown":["Example"]}}}}])")},
  {TEXT("ZeroUses"),TEXT(R"("additionalSpells":[{"innate":{"1":{"daily":{"0":["Example"]}}}}])")},
  {TEXT("MissingResource"),TEXT(R"("additionalSpells":[{"innate":{"1":{"resource":{"1":["Example"]}}}}])")},
  {TEXT("CastSuffix"),TEXT(R"("additionalSpells":[{"known":{"1":["Example|SYN#unknown"]}}])")},
  {TEXT("SpellUid"),TEXT(R"("additionalSpells":[{"known":{"1":["Example|SYN|extra"]}}])")},
  {TEXT("MixedSelection"),TEXT(R"("additionalSpells":[{"known":{"1":[{"choose":"level=0","all":"level=0"}]}}])")},
  {TEXT("ExcessChoice"),TEXT(R"("additionalSpells":[{"known":{"1":[{"choose":{"from":["Example"],"count":2}}]}}])")},
  {TEXT("AmbiguousChoiceCount"),TEXT(R"("additionalSpells":[{"known":{"1":[{"choose":{"from":["Example"],"count":1},"count":1}]}}])")},
  {TEXT("GrantAbility"),TEXT(R"("additionalSpells":[{"ability":"unknown","known":{"1":["Example"]}}])")},
  {TEXT("SpellListType"),TEXT(R"("additionalSpells":[{"known":{"1":"Example"}}])")},
  {TEXT("AllWithCount"),TEXT(R"("additionalSpells":[{"known":{"1":[{"all":"level=0","count":1}]}}])")},
  {TEXT("EmptySpellOptions"),TEXT(R"("additionalSpells":[{"known":{"1":[{"choose":{"from":[]}}]}}])")},
  {TEXT("FixedCount"),TEXT(R"("spellsKnownProgressionFixedByLevel":{"11":{"6":-1}})")},
  {TEXT("FixedLevel"),TEXT(R"("spellsKnownProgressionFixedByLevel":{"0":{"6":1}})")},
  {TEXT("AllowLowerFlag"),TEXT(R"("spellsKnownProgressionFixedAllowLowerLevel":1)")},
  {TEXT("ReprintFlag"),TEXT(R"("isReprinted":1)")},
  {TEXT("CitationSource"),TEXT(R"("otherSources":[{"source":""}])")},
  {TEXT("CitationPage"),TEXT(R"("otherSources":[{"source":"SYN","page":false}])")}
 };
 auto Bad=Declaration(Cases[Parameters]);Bad.JsonText=Bad.JsonText.Replace(TEXT("Invented Conjurer"),TEXT("Invalid Conjurer"));
 const auto Result=FDnd5eJsonClassReader::ReadDocuments({Complete(),Bad});
 TestTrue(TEXT("A malformed later declaration fails atomically with source-located errors"),Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&Result.CopiesResolved==0&&Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&!D.JsonPointer.IsEmpty();}));return !HasAnyErrors();
}
#endif
