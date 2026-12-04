// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Dnd5eTags.h"

namespace
{
 FDnd5eJsonDocument Document(const FString& Fields)
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("grants-test");D.Context.RelativeFilePath=TEXT("grants.json");
  D.JsonText=TEXT("{\"class\":[{\"name\":\"Invented Scholar\",\"source\":\"SYN\",")+Fields+TEXT("}]}");return D;
 }
 FDnd5eJsonDocument Grants()
 {
  auto D=Document(TEXT(R"json(
   "primaryAbility":[{"str":true},{"dex":true,"wis":true}],
   "startingProficiencies":{
    "skills":[{"choose":{"from":["arcana","history"],"count":1}},{"any":3}],
    "armor":[{"proficiency":"shield","full":"shields with a restriction"}],"armorProficiencies":[{"shield":true}],
    "weapons":["simple",{"proficiency":"firearms","optional":true}],
    "weaponProficiencies":[{"simple":true,"all":{"fromFilter":"type=martial weapon|property=light"}}],
    "tools":["Choose an instrument or artisan tool"],"toolProficiencies":[{"anyMusicalInstrument":1},{"anyArtisansTool":1}]},
   "multiclassing":{"requirements":{"str":13,"or":[{"dex":13,"wis":13}],"entries":["Additional authored requirement."]},"proficienciesGained":{"skills":[{"any":1}]}},
   "optionalfeatureProgression":[{"name":"Invented Techniques","featureType":["SYN"],"progression":[0,2,2],"required":{"2":["Invented Focus|SYN"]}}],
   "featProgression":[{"name":"Invented Feats","category":["SYN"],"progression":{"10":2,"2":1}}],
   "itemMasteries":false,"itemMasteriesProgression":{"1":2,"4":3}
  )json"));
  D.JsonText.RemoveFromEnd(TEXT("]}"));
  D.JsonText+=TEXT(",{\"name\":\"Invented Copy\",\"source\":\"NEW\",\"_copy\":{\"name\":\"Invented Scholar\",\"source\":\"SYN\"}}]}");return D;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassGrantTest,"Dnd5e.Classes.Grants.ImportAndValidation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassGrantTest::RunTest(const FString& Parameters)
{
 const auto Result=FDnd5eJsonClassReader::ReadDocuments({Grants()});
 if (!TestTrue(TEXT("Grants import successfully"),Result.Status==EDnd5eJsonReadStatus::Success))
 { for (const auto& D:Result.Diagnostics) { AddError(D.JsonPointer+TEXT(" ")+D.Message); } return false; }
 const auto& R=Result.Records[0];
 TestTrue(TEXT("Primary ability alternatives preserve AND inside OR"),R.PrimaryAbilities.Num()==2&&R.PrimaryAbilities[0].Abilities.Num()==1&&R.PrimaryAbilities[1].Abilities.Num()==2);
 const auto* Skills=R.StartingProficiencies.FindByPredicate([](const auto& G){return G.Domain==EDnd5eProficiencyDomain::Skill;});
 const auto* Tools=R.StartingProficiencies.FindByPredicate([](const auto& G){return G.Domain==EDnd5eProficiencyDomain::Tool;});
 const auto* Weapons=R.StartingProficiencies.FindByPredicate([](const auto& G){return G.Domain==EDnd5eProficiencyDomain::Weapon;});
 const auto* Armor=R.StartingProficiencies.FindByPredicate([](const auto& G){return G.Domain==EDnd5eProficiencyDomain::Armor;});
 TestTrue(TEXT("Fixed selections, explicit pools and mutually exclusive alternatives remain separate"),Skills&&Tools&&Skills->Alternatives.Num()==2&&Skills->Alternatives[0].Choices[0].From.Num()==2&&Skills->Alternatives[0].Choices[0].Count==1&&Skills->Alternatives[1].Choices[0].Pool==TEXT("any")&&Tools->Alternatives.Num()==2);
 TestTrue(TEXT("Filters remain declarative and all-matches is distinct from a counted choice"),Weapons&&Weapons->Alternatives[0].Fixed==TArray<FString>{TEXT("simple")}&&Weapons->Alternatives[0].Choices[0].bAll&&Weapons->Alternatives[0].Choices[0].Count==0&&Weapons->Alternatives[0].Choices[0].Filter==TEXT("type=martial weapon|property=light"));
 TestTrue(TEXT("Presentation restrictions and optional proficiencies are preserved separately"),Weapons&&Weapons->Display.Num()==2&&Weapons->Display[1].bOptional&&Armor&&Armor->Display[0].Proficiency==TEXT("shield")&&!Armor->Display[0].Display.IsEmpty());
 TestTrue(TEXT("Multiclass requirements preserve all minima and each OR group"),R.bHasMulticlassing&&R.bHasMulticlassRequirements&&R.MulticlassRequirements.AllOf.Num()==1&&R.MulticlassRequirements.AnyGroups.Num()==1&&R.MulticlassRequirements.AnyGroups[0].Minimums.Num()==2&&!R.MulticlassRequirements.Entries.IsEmpty()&&R.MulticlassProficiencies.Num()==1);
 TestTrue(TEXT("Dense counts include explicit zeros and required selectors retain explicit source"),R.GrantProgressions.Num()==3&&R.GrantProgressions[0].bDense&&R.GrantProgressions[0].Steps[0].Count==0&&R.GrantProgressions[0].Steps[1].Required.Num()==1&&R.GrantProgressions[0].Steps[1].Required[0].SourceId==TEXT("SYN"));
 TestTrue(TEXT("Sparse progression is sorted without filling omitted levels or converting totals to deltas"),!R.GrantProgressions[1].bDense&&R.GrantProgressions[1].Steps.Num()==2&&R.GrantProgressions[1].Steps[0].Level==2&&R.GrantProgressions[1].Steps[1].Level==10&&R.GrantProgressions[1].Steps[1].Count==2);
 TestTrue(TEXT("Explicit false mastery flag differs from an omitted flag"),R.bHasItemMasteries&&!R.bItemMasteries&&R.GrantProgressions[2].Category==Dnd5e::Category::ItemMastery);
 TestTrue(TEXT("Converted declarations no longer count as unmodeled root fields"),R.PreservedFields.IsEmpty());
 const auto& Copy=Result.Records[1];
 TestTrue(TEXT("Copied grant metadata retains parent publication and exact field origin"),Copy.StartingProficiencies.Num()==R.StartingProficiencies.Num()&&Copy.StartingProficiencies[0].Metadata.SourceId==TEXT("SYN")&&Copy.StartingProficiencies[0].Metadata.JsonPointer==TEXT("/class/0/startingProficiencies/skills")&&Copy.GrantProgressions[0].Metadata.AdditionalMetadataJson.Contains(TEXT("Invented Techniques")));
 FDnd5eClassCatalog Catalog;TArray<FDnd5eDiagnostic> Issues;
 TestTrue(TEXT("Valid grant snapshot is accepted"),Catalog.ReplaceRecords(Result.Records,Issues));
 auto Invalid=Result.Records;Invalid[0].StartingProficiencies[0].Alternatives[0].Choices[0].Count=99;
 TestTrue(TEXT("Invalid native choice cannot replace a valid catalog"),!Catalog.ReplaceRecords(Invalid,Issues)&&Catalog.GetRecordCount()==2);
 Invalid=Result.Records;Invalid[0].GrantProgressions[1].Steps[1].Level=2;
 TestTrue(TEXT("Duplicate native progression levels are rejected"),!Catalog.ReplaceRecords(Invalid,Issues)&&Catalog.GetRecordCount()==2);
 Invalid=Result.Records;Invalid[0].MulticlassRequirements.AllOf[0].Minimum=0;
 TestTrue(TEXT("Native requirement minima are validated"),!Catalog.ReplaceRecords(Invalid,Issues));
 Invalid=Result.Records;Invalid[0].PrimaryAbilities[0].Abilities.AddTag(Dnd5e::Category::Spell);
 TestTrue(TEXT("Primary ability groups reject unrelated tags"),!Catalog.ReplaceRecords(Invalid,Issues));
 const auto Empty=FDnd5eJsonClassReader::ReadDocuments({Document(TEXT("\"multiclassing\":{},\"startingProficiencies\":{}"))});
 TestTrue(TEXT("Explicit empty grant objects remain distinct from omitted objects"),Empty.Status==EDnd5eJsonReadStatus::Success&&Empty.Records[0].bHasMulticlassing&&!Empty.Records[0].bHasMulticlassRequirements&&Empty.Records[0].bHasStartingProficiencies);
 const auto Omitted=FDnd5eJsonClassReader::ReadDocuments({Document(TEXT("\"edition\":\"one\""))});
 TestTrue(TEXT("Omitted declarations do not invent requirements or proficiencies"),Omitted.Status==EDnd5eJsonReadStatus::Success&&!Omitted.Records[0].bHasMulticlassing&&!Omitted.Records[0].bHasStartingProficiencies&&!Omitted.Records[0].bHasItemMasteries);
 return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eClassGrantRejectTest,"Dnd5e.Classes.Grants.Reject",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
void FDnd5eClassGrantRejectTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
 const TCHAR* Cases[]={TEXT("UnknownAbility"),TEXT("EmptyAbility"),TEXT("NonBooleanAbility"),TEXT("ZeroMinimum"),TEXT("UnknownRequirement"),TEXT("EmptyOr"),TEXT("ExcessChoice"),TEXT("NegativePool"),TEXT("WrongDomainPool"),TEXT("FalseFixed"),TEXT("UnknownProficiencyField"),TEXT("BadOptionalFlag"),TEXT("NoncanonicalLevel"),TEXT("FractionalCount"),TEXT("ExcessRequired"),TEXT("NonBooleanMastery")};
 for (const TCHAR* C:Cases) { Names.Add(C);Commands.Add(C); }
}
bool FDnd5eClassGrantRejectTest::RunTest(const FString& Parameters)
{
 const TMap<FString,FString> Cases={
  {TEXT("UnknownAbility"),TEXT(R"("primaryAbility":[{"luck":true}])")},
  {TEXT("EmptyAbility"),TEXT(R"("primaryAbility":[{}])")},
  {TEXT("NonBooleanAbility"),TEXT(R"("primaryAbility":[{"str":1}])")},
  {TEXT("ZeroMinimum"),TEXT(R"("multiclassing":{"requirements":{"str":0}})")},
  {TEXT("UnknownRequirement"),TEXT(R"("multiclassing":{"requirements":{"unknown":13}})")},
  {TEXT("EmptyOr"),TEXT(R"("multiclassing":{"requirements":{"or":[{}]}})")},
  {TEXT("ExcessChoice"),TEXT(R"("startingProficiencies":{"skills":[{"choose":{"from":["arcana"],"count":2}}]})")},
  {TEXT("NegativePool"),TEXT(R"("startingProficiencies":{"tools":["A tool"],"toolProficiencies":[{"anyArtisansTool":-1}]})")},
  {TEXT("WrongDomainPool"),TEXT(R"("startingProficiencies":{"skills":[{"anyMusicalInstrument":1}]})")},
  {TEXT("FalseFixed"),TEXT(R"("startingProficiencies":{"armorProficiencies":[{"light":false}]})")},
  {TEXT("UnknownProficiencyField"),TEXT(R"("startingProficiencies":{"unknown":[]})")},
  {TEXT("BadOptionalFlag"),TEXT(R"("startingProficiencies":{"weapons":[{"proficiency":"simple","optional":1}]})")},
  {TEXT("NoncanonicalLevel"),TEXT(R"("itemMasteriesProgression":{"01":2})")},
  {TEXT("FractionalCount"),TEXT(R"("itemMasteriesProgression":{"1":1.5})")},
  {TEXT("ExcessRequired"),TEXT(R"("optionalfeatureProgression":[{"name":"Sample","featureType":["SYN"],"progression":{"1":0},"required":{"1":["Sample|SYN"]}}])")},
  {TEXT("NonBooleanMastery"),TEXT(R"("itemMasteries":1)")}
 };
 auto Bad=Document(Cases[Parameters]);Bad.JsonText=Bad.JsonText.Replace(TEXT("Invented Scholar"),TEXT("Invalid Scholar"));
 const auto Result=FDnd5eJsonClassReader::ReadDocuments({Grants(),Bad});
 TestTrue(TEXT("Malformed later grant rejects all candidates with a located error"),Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&Result.CopiesResolved==0&&Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&!D.JsonPointer.IsEmpty();}));return !HasAnyErrors();
}
#endif
