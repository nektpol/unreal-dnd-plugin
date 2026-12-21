// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "Dnd5eVehicleFixtures.h"
#include "Vehicles/Dnd5eVehicleLibrary.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVehicleReaderTest,"Dnd5e.Vehicles.Reader.MixedPublications",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVehicleReaderTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVehicleFixtures;
 using Match=EDnd5eOptionMatchStatus;
 using Kind=EDnd5eVehicleKind;
 const FString NS=TEXT("vehicle-test");
 TStrongObjectPtr<UDnd5eVehicleCatalogObject> Catalog(NewObject<UDnd5eVehicleCatalogObject>());
 const auto Result=UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Supplements(),Examples()});
 if (!TestTrue(TEXT("Both categories publish together"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==4&&Catalog->GetRecordCount()==4)) { return false; }
 const auto& T=Result.Records[0];const auto& Alt=Result.Records[1];const auto& F=Result.Records[2];const auto& H=Result.Records[3];
 TestTrue(TEXT("Category identity"),T.Kind==Kind::Ship&&H.Kind==Kind::Upgrade&&T.Header.RecordId!=H.Header.RecordId&&
  H.UpgradeTypes.Num()==2&&H.OtherSources.Num()==1&&H.OtherSources[0].Page.Number==7);
 TestTrue(TEXT("Supplement identity"),Result.SupplementsAttached==1&&Result.UnmatchedSupplements==1&&T.bHasSupplementaryContent&&!H.bHasSupplementaryContent);
 TestTrue(TEXT("Crew requirements sorted by action count"),T.ActionThresholds.Num()==3&&T.ActionThresholds[0].MinimumCrew==0&&T.ActionThresholds[2].MinimumCrew==4);
 TestTrue(TEXT("Zero ability distinct from omitted"),T.Abilities.Num()==2&&T.Abilities[1].Score==0);
 TestTrue(TEXT("Capacity and units"),T.CargoCapacity.Unit==EDnd5eMassUnit::Tons&&T.CargoCapacity.Amount.Decimal==0.5&&
  Alt.CargoCapacity.Unit==EDnd5eMassUnit::Pounds&&Alt.CargoCapacity.Amount.Integer==25&&!F.CargoNote.IsEmpty()&&F.CargoCapacity.Unit==EDnd5eMassUnit::Unspecified);
 TestTrue(TEXT("Conditional flight, pace and half miles"),T.Travel.Num()==2&&T.Travel[0].bHasMode&&T.bCanHover&&T.Travel[0].Speed.Amount.Integer==40&&
  !T.Travel[0].Condition.IsEmpty()&&T.Travel[0].MilesPerHour.Decimal==3.5&&T.Travel[1].Speed.Unit==EDnd5eDistanceUnit::Unspecified&&T.Travel[1].MilesPerHour.Integer==2);
 TestTrue(TEXT("Scalar speed and pace"),Alt.Travel.Num()==1&&!Alt.Travel[0].bHasMode&&Alt.Travel[0].Speed.Amount.Integer==50&&Alt.Travel[0].MilesPerHour.Integer==4);
 TestTrue(TEXT("Hit point variants"),T.Hull.DamageThreshold==5&&Alt.Integrity.MishapThreshold==8&&F.Integrity.HitPointFormula.Expression==TEXT("1d8 + 1")&&
  F.Integrity.ArmorClass==12&&F.Integrity.ArmorSources.Num()==1&&F.Integrity.HitPoints==5);
 TestTrue(TEXT("Independent part speeds, notes and actions"),T.Components.Num()==4&&T.Components[1].Speeds.Num()==1&&T.Components[1].bIsControl&&
  T.Components[2].Costs.Num()==2&&T.Components[2].Costs[0].Cost.IsEmpty()&&!T.Components[2].Costs[0].Note.IsEmpty()&&
  T.Components[2].Costs[1].Cost.Num()==1&&T.Components[2].Costs[1].Cost[0].Amount.Integer==25&&T.Components[2].Actions.Num()==1);
 TestTrue(TEXT("Kind and scope filters"),Catalog->QueryIds(NS,Kind::Ship).Num()==1&&Catalog->QueryIds(TEXT("other"),Kind::Unspecified).IsEmpty());
 TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Reference coverage"),UDnd5eVehicleLibrary::CollectVehicleReferences(T,Links,Issues)&&Links.Num()==4&&Issues.IsEmpty())) { return false; }
 TestTrue(TEXT("Located references"),Links[2].ContentPath.StartsWith(TEXT("/Components/2/Actions/"))&&Links[3].ContentPath==TEXT("/ReprintSelectors/0"));
 TArray<FDnd5eRecordId> Candidates;FDnd5eVehicleRecord Out;
 const auto& Exact=Links[0].Reference;
 TestTrue(TEXT("Cross-category link"),Exact.bHasTargetRecordId&&Exact.TargetRecordId==H.Header.RecordId&&
  Catalog->ResolveReference(NS,Exact,Out,Candidates)==Match::Matched&&Out.Header.RecordId==H.Header.RecordId);
 TestTrue(TEXT("Omitted publication only enumerates vehicles"),Catalog->ResolveReference(NS,Links[1].Reference,Out,Candidates)==Match::MissingSource&&
  Candidates.Num()==2&&!Candidates.Contains(H.Header.RecordId)&&Out.Header.DisplayName.IsEmpty());
 TestTrue(TEXT("Vehicle token and reprint agree"),Links[2].Reference.bHasTargetRecordId&&Links[2].Reference.TargetRecordId==Links[3].Reference.TargetRecordId&&
  Catalog->ResolveReference(NS,Links[3].Reference,Out,Candidates)==Match::Matched&&Out.Header.RecordId==Alt.Header.RecordId);
 TestTrue(TEXT("Foreign namespace"),Catalog->ResolveReference(TEXT("other"),Exact,Out,Candidates)==Match::InvalidInput&&Candidates.IsEmpty());
 auto Conflict=Exact;Conflict.TargetSelector.Category=Dnd5e::Category::Vehicle;
 TestTrue(TEXT("Contradictory link"),Catalog->ResolveReference(NS,Conflict,Out,Candidates)==Match::InvalidInput);
 const auto Extra=UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Doc(TEXT(R"json({"vehicle":[{"vehicleType":"OBJECT","terrain":["sea"],"name":"Sample","source":"SYN","entries":["Text."],"extra":{"x":1}}]})json"))});
 TestTrue(TEXT("Unknown fields retain evidence"),Extra.Records.Num()==1&&Extra.Records[0].PreservedFields.Num()==1&&
  Extra.Records[0].PreservedFields[0].Metadata.JsonPointer==TEXT("/vehicle/0/extra")&&
  Extra.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==TEXT("Dnd5e.Vehicles.PreservedDeclaration");}));
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVehicleRejectTest,"Dnd5e.Vehicles.Reader.AtomicFailure",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVehicleRejectTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eVehicleFixtures;
 TStrongObjectPtr<UDnd5eVehicleCatalogObject> Catalog(NewObject<UDnd5eVehicleCatalogObject>());
 const auto Good=UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Examples(),Supplements()});
 if (!TestTrue(TEXT("Fixture published"),Good.Records.Num()==4&&Good.Records[0].Components.Num()==4)) { return false; }
 const auto Reject=[&](const TCHAR* From,const TCHAR* To,const TCHAR* Pointer)
 {
  auto Bad=Examples();Bad.Context.RelativeFilePath=TEXT("bad.json");
  Bad.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive);
  const auto Result=UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Supplements(),Bad});
  TestTrue(Pointer,Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&Result.SupplementsAttached==0&&
   Result.Diagnostics.ContainsByPredicate([&](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&D.RelativeFilePath==TEXT("bad.json")&&D.JsonPointer.StartsWith(Pointer);}));
 };
 Reject(TEXT("\"SHIP\""),TEXT("\"BAD\""),TEXT("/vehicle/0/vehicleType"));
 Reject(TEXT("\"sea\""),TEXT("\"air\""),TEXT("/vehicle/0/terrain/1"));
 Reject(TEXT("\"SHP:H\""),TEXT("\"SHP:M\""),TEXT("/vehicleUpgrade/0/upgradeType/1"));
 Reject(TEXT("\"capCrew\":5"),TEXT("\"capCrew\":-1"),TEXT("/vehicle/0/capCrew"));
 Reject(TEXT("60 ft."),TEXT("60 m"),TEXT("/vehicle/0/dimensions/0"));
 Reject(TEXT("\"count\":2"),TEXT("\"count\":0"),TEXT("/vehicle/0/weapon/0/count"));
 Reject(TEXT("\"cost\":25"),TEXT("\"cost\":-1"),TEXT("/vehicle/0/weapon/0/costs/1/cost"));
 Reject(TEXT("\"number\":40"),TEXT("\"number\":-1"),TEXT("/vehicle/0/speed/fly/number"));
 Reject(TEXT("\"swim\":2"),TEXT("\"swim\":\"fast\""),TEXT("/vehicle/0/pace/swim"));
 Reject(TEXT("\"hp\":35"),TEXT("\"hp\":-1"),TEXT("/vehicle/1/hp/hp"));
 Reject(TEXT("\"terrain\":[\"land\"],\"dex\""),TEXT("\"terrain\":[\"land\"],\"upgradeType\":[],\"dex\""),TEXT("/vehicle/1/upgradeType"));
 Reject(TEXT("\"SYN\",\"page\":4"),TEXT("\"SYN\",\"hasToken\":true,\"page\":4,\"_copy\":{}"),TEXT("/vehicle/0/_copy"));
 const auto Joined=UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Examples(),Maps()});
 if (!TestTrue(TEXT("Forward local map link"),Joined.Records.Num()==4&&Joined.Records[2].SupplementaryContent.Images.Num()==2)) { return false; }
 const auto* Image=Joined.Records[2].SupplementaryContent.Images[0].Payload.GetPtr<FDnd5eImageContent>();
 TestTrue(TEXT("Grid keeps signed and explicit zero offsets"),Image&&Image->Classification.HasTagExact(Dnd5e::Content::ImageRole::PlayerMap)&&Image->Grid.Size==50&&
  Image->Grid.bHasOffsetX&&Image->Grid.OffsetX==-3&&Image->Grid.bHasOffsetY&&Image->Grid.OffsetY==0&&Image->Grid.Scale==2&&Image->ParentAnchorId==TEXT("abc"));
 auto Bad=Maps();Bad.JsonText.ReplaceInline(TEXT("\"size\":50"),TEXT("\"size\":0"));
 TestTrue(TEXT("Invalid grid"),UDnd5eJsonVehicleLibrary::BuildCatalog(Catalog.Get(),{Examples(),Bad}).Status==EDnd5eJsonReadStatus::Failure);
 auto Records=Joined.Records;TArray<FDnd5eDiagnostic> Issues;
 auto& Images=Records[2].SupplementaryContent.Images;
 Images.RemoveAt(1);
 TestFalse(TEXT("Missing map in this gallery"),Catalog->ReplaceRecords(Records,Issues));
 Records=Joined.Records;Records[0].ActionThresholds[2].MinimumCrew=0;
 TestFalse(TEXT("Inconsistent action thresholds"),Catalog->ReplaceRecords(Records,Issues));
 Records=Joined.Records;Records[3].Travel=Records[0].Travel;
 TestFalse(TEXT("Vehicle travel on an upgrade"),Catalog->ReplaceRecords(Records,Issues));
 Records=Joined.Records;Records[1].Token.Kind=EDnd5eMediaReferenceKind::DatasetRelative;Records[1].Token.RelativePath=TEXT("../foreign.webp");
 TestFalse(TEXT("Traversal in local token"),Catalog->ReplaceRecords(Records,Issues));
 Records=Joined.Records;Records[1]=Records[0];
 TestFalse(TEXT("Duplicate ID"),Catalog->ReplaceRecords(Records,Issues));
 FDnd5eVehicleRecord Out;
 TestTrue(TEXT("All failures retain the previous catalog"),Catalog->GetRecordCount()==4&&Catalog->TryGetRecord(Joined.Records[2].Header.RecordId,Out)&&Out.SupplementaryContent.Images.Num()==2);
 return !HasAnyErrors();
}
#endif
