// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"

namespace
{
 FDnd5eJsonDocument Primary()
 {
  FDnd5eJsonDocument D; D.Context.DatasetNamespace=TEXT("classes-test"); D.Context.RelativeFilePath=TEXT("classes.json");
  D.JsonText=TEXT(R"json({"class":[{"name":"Invented Warrior","source":"PHB","edition":"classic","isReprinted":true,"hd":{"number":1,"faces":10},"proficiency":["str","con"],"classFeatures":[{"classFeature":"Training|Invented Warrior||1","gainSubclassFeature":true}],"cantripProgression":[0,1],"classTableGroups":[{"colLabels":["Bonus","Die","Speed"],"rows":[[{"type":"bonus","value":2},{"type":"dice","toRoll":[{"number":1,"faces":6}],"rollable":true},{"type":"bonusSpeed","value":0}],[2,3,4]]}],"startingEquipment":{"defaultData":[{"a":["Invented Item|SYN"]}]}}],
  "subclass":[{"name":"Invented Path","shortName":"Path","source":"SYN","className":"Invented Warrior","classSource":"PHB","page":7,"subclassFeatures":["Path Gift|Invented Warrior||Path|SYN|3"]},
   {"name":"Invented Copy Path","shortName":"CopyPath","source":"NEW","className":"Invented Warrior","classSource":"PHB","_copy":{"name":"Invented Path","shortName":"Path","source":"SYN","className":"Invented Warrior","classSource":"PHB","_preserve":{"page":true}}}],
  "classFeature":[{"name":"Training","source":"PHB","className":"Invented Warrior","classSource":"PHB","level":1,"entries":[{"type":"options","count":1,"entries":[{"type":"refSubclassFeature","subclassFeature":"Path Gift|Invented Warrior||Path|SYN|3"},{"type":"refOptionalfeature","optionalfeature":"Invented Option"}]},"{@class Invented Warrior|PHB}","{@subclass Path|Invented Warrior|PHB|SYN}","{@itemMastery Invented Mastery|SYN}"]}],
  "subclassFeature":[{"name":"Path Gift","source":"SYN","className":"Invented Warrior","classSource":"PHB","subclassShortName":"Path","subclassSource":"SYN","level":3,"page":9,"entries":["Original gift."]},
   {"name":"Path Gift","source":"SYN","className":"Invented Warrior","classSource":"PHB","subclassShortName":"Path","subclassSource":"SYN","level":6,"entries":["Later gift."]},
   {"name":"Copied Gift","source":"NEW","className":"Invented Warrior","classSource":"PHB","subclassShortName":"CopyPath","subclassSource":"NEW","level":3,"_copy":{"name":"Path Gift","source":"SYN","className":"Invented Warrior","classSource":"PHB","subclassShortName":"Path","subclassSource":"SYN","level":3,"_preserve":{"page":true}}}]})json");
  return D;
 }
 FDnd5eJsonDocument Fluff()
 {
  auto D=Primary(); D.Context.RelativeFilePath=TEXT("fluff.json");
  D.JsonText=TEXT(R"json({"classFluff":[{"name":"Invented Warrior","source":"PHB","entries":["Invented warrior lore."]}],
   "subclassFluff":[{"name":"Invented Path","shortName":"Path","source":"SYN","className":"Invented Warrior","classSource":"PHB","images":[{"type":"image","href":{"type":"internal","path":"test/base.webp"}}]},
   {"name":"Invented Copy Path","shortName":"CopyPath","source":"NEW","className":"Invented Warrior","classSource":"PHB","_copy":{"name":"Invented Path","shortName":"Path","source":"SYN","className":"Invented Warrior","classSource":"PHB","_mod":{"images":{"mode":"appendArr","items":{"type":"image","href":{"type":"internal","path":"test/extra.webp"}}}}}}]})json"); return D;
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassImportTest,"Dnd5e.Classes.ImportAndLookup",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassImportTest::RunTest(const FString& Parameters)
{
 const auto Result=FDnd5eJsonClassReader::ReadDocuments({Fluff(),Primary()});
 if (!TestTrue(TEXT("All four domains and copied lore read"),Result.Status==EDnd5eJsonReadStatus::Success))
 { for (const auto& D:Result.Diagnostics) { if (D.Severity==EDnd5eDiagnosticSeverity::Error) { AddError(D.JsonPointer+TEXT(" ")+D.Message); } } return false; }
 TestEqual(TEXT("Seven qualified records"),Result.Records.Num(),7); TestEqual(TEXT("Two primary copies resolved"),Result.CopiesResolved,2);
 FDnd5eClassCatalog Catalog; TArray<FDnd5eDiagnostic> Diagnostics;
 if (!TestTrue(TEXT("Catalog accepts the records"),Catalog.ReplaceRecords(Result.Records,Diagnostics))) { return false; }
 const auto& Warrior=Result.Records[0];
 TestTrue(TEXT("Class values and explicit edition are typed"),Warrior.bHasHitDice&&Warrior.HitDice.Expression==TEXT("1d10")&&Warrior.SavingThrows.HasTagExact(Dnd5e::Ability::Strength)&&
  Warrior.Header.Classification.HasTagExact(Dnd5e::Rules::Edition::Original2014)&&Warrior.LevelTables.Num()==1&&Warrior.Progressions.Num()==1);
 FDnd5eTableContent Table; FDnd5eParagraphContent Cell; FDnd5eNumberContent Bonus; FDnd5eAnnotationContent Dice;
 TestTrue(TEXT("Class level tables preserve signed bonuses, dice and zero speed values"),UDnd5eContentLibrary::TryGetTable(Warrior.LevelTables[0],Table)&&
  UDnd5eContentLibrary::TryGetParagraph(Table.Rows[0].Cells[0].Blocks[0],Cell)&&UDnd5eContentLibrary::TryGetNumber(Cell.Inlines[0],Bonus)&&Bonus.Value.Integer==2&&
  UDnd5eContentLibrary::TryGetParagraph(Table.Rows[0].Cells[1].Blocks[0],Cell)&&UDnd5eContentLibrary::TryGetAnnotation(Cell.Inlines[0],Dice)&&Dice.Kind==Dnd5e::Content::Annotation::DiceRoll&&
  UDnd5eContentLibrary::TryGetParagraph(Table.Rows[0].Cells[2].Blocks[0],Cell)&&UDnd5eContentLibrary::TryGetNumber(Cell.Inlines[0],Bonus)&&Bonus.Value.Integer==0);
 TestTrue(TEXT("Starting equipment is a typed bundle of item selectors"),Warrior.bHasStartingEquipment&&Warrior.StartingEquipment.Choices.Num()==1&&Warrior.StartingEquipment.Choices[0].Options[0].Items[0].Item.Name==TEXT("Invented Item"));
 TestTrue(TEXT("Reprint flags have typed presence and value"),Warrior.bHasIsReprinted&&Warrior.bIsReprinted&&Warrior.PreservedFields.IsEmpty());
 TestTrue(TEXT("Declared source omissions and effective UID defaults stay separate"),Warrior.Features.Num()==1&&Warrior.Features[0].bAppliedSourceDefaults&&!Warrior.Features[0].DeclaredSelector.bHasSource&&Warrior.Features[0].EffectiveSelector.SourceId==TEXT("PHB"));
 FDnd5eClassRecord Feature;
 TestTrue(TEXT("Class feature link retrieves the exact record"),Catalog.TryGetRecord(Warrior.Features[0].TargetId,Feature)&&Feature.Level==1);
 FDnd5eChoiceContent Choice;
 TestTrue(TEXT("Options preserve choice cardinality and reference data"),UDnd5eContentLibrary::TryGetChoice(Feature.Description[0],Choice)&&Choice.bHasCount&&Choice.Count==1&&Choice.Options.Num()==2);
 TestTrue(TEXT("Choice Content passes the common validator"),UDnd5eContentValidationLibrary::ValidateContent(Feature.Header.RecordId,Feature.Description).bValid);
 FDnd5eParagraphContent Paragraph; FDnd5eReferenceContent Reference;
 if (TestTrue(TEXT("Feature choices contain typed references"),UDnd5eContentLibrary::TryGetParagraph(Choice.Options[0],Paragraph)&&UDnd5eContentLibrary::TryGetReference(Paragraph.Inlines[0],Reference)))
 {
  TArray<FDnd5eRecordId> Candidates; FDnd5eClassRecord Target;
  TestTrue(TEXT("Explicit UID-format defaults resolve the referenced subclass feature"),Catalog.ResolveReference(TEXT("classes-test"),Reference,false,Target,Candidates)==EDnd5eClassMatchStatus::Matched&&Target.Level==3);
 }
 for (int32 Index : {1,2})
 {
  FDnd5eParagraphContent Body; FDnd5eReferenceContent Ref; TArray<FDnd5eRecordId> Matches; FDnd5eClassRecord Target;
  TestTrue(TEXT("Inline class and subclass references share catalog resolution"),Feature.Description.IsValidIndex(Index)&&UDnd5eContentLibrary::TryGetParagraph(Feature.Description[Index],Body)&&UDnd5eContentLibrary::TryGetReference(Body.Inlines[0],Ref)&&
   Catalog.ResolveReference(TEXT("classes-test"),Ref,false,Target,Matches)==EDnd5eClassMatchStatus::Matched);
 }
 const auto* Copy=Result.Records.FindByPredicate([](const auto& R){return R.Header.DisplayName==TEXT("Copied Gift");});
 TestTrue(TEXT("Copied descriptions keep their contributing location and source"),Copy&&Copy->Header.Provenance.Num()==2&&Copy->Header.Provenance[0].Page.Number==9&&Copy->Description[0].Metadata.SourceId==TEXT("SYN")&&Copy->Description[0].Metadata.JsonPointer==TEXT("/subclassFeature/0/entries/0"));
 const auto* CopyPath=Result.Records.FindByPredicate([](const auto& R){return R.ShortName==TEXT("CopyPath");});
 TestTrue(TEXT("Copied supplementary images append without mutating the parent"),CopyPath&&CopyPath->bHasSupplementaryContent&&CopyPath->SupplementaryContent.Images.Num()==2);
 FDnd5eRecordSelector Declared; Dnd5e::Classes::ParseFeatureUid(TEXT("Path Gift|Invented Warrior||Path|SYN|3"),Dnd5e::Category::SubclassFeature,false,Declared);
 TArray<FDnd5eRecordId> Candidates;
 TestTrue(TEXT("Plain selector matching does not silently apply UID defaults"),Catalog.MatchSelector(TEXT("classes-test"),Declared,Candidates)==EDnd5eClassMatchStatus::MissingSource);
 Reference={};Reference.bHasTargetSelector=true;Reference.TargetSelector=Declared;
 auto Invalid=Declared; Invalid.Qualifier.GetMutable<FDnd5eSubclassFeatureSelector>().ClassFeature.Level=0;
 TestTrue(TEXT("Invalid feature levels are not reported as missing sources"),Catalog.MatchSelector(TEXT("classes-test"),Invalid,Candidates)==EDnd5eClassMatchStatus::InvalidInput);
 TestTrue(TEXT("Default normalization is an explicit resolver option"),Catalog.ResolveReference(TEXT("classes-test"),Reference,true,Feature,Candidates)==EDnd5eClassMatchStatus::Matched&&Feature.Level==3);
 FDnd5eRecordId Level3=Feature.Header.RecordId; Dnd5e::Classes::ParseFeatureUid(TEXT("Path Gift|Invented Warrior||Path|SYN|6"),Dnd5e::Category::SubclassFeature,true,Declared);
 FDnd5eRecordId Level6;Dnd5e::Classes::TryMakeId(TEXT("classes-test"),Declared,Level6);
 TestTrue(TEXT("Same-name features at distinct levels have distinct identities"),Level3!=Level6&&Catalog.TryGetRecord(Level6,Feature)&&Feature.Level==6);
 Feature.Header.DisplayName=TEXT("Edited copy"); Catalog.TryGetRecord(Level6,Feature); TestEqual(TEXT("Read values are independent"),Feature.Header.DisplayName,FString(TEXT("Path Gift")));
 auto Duplicate=Result.Records;Duplicate.Add(Result.Records[0]);
 TestTrue(TEXT("Failed replacement preserves the active catalog"),!Catalog.ReplaceRecords(Duplicate,Diagnostics)&&Catalog.GetRecordCount()==7);
 return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eClassRejectTest,"Dnd5e.Classes.Reject",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
void FDnd5eClassRejectTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{for (const TCHAR* Name:{TEXT("Cycle"),TEXT("MissingCopy"),TEXT("BadLevel"),TEXT("BadLink"),TEXT("Duplicate"),TEXT("UnsupportedModifier"),TEXT("MalformedLater")}){Names.Add(Name);Commands.Add(Name);}}
bool FDnd5eClassRejectTest::RunTest(const FString& Parameters)
{
 auto D=Primary();TArray<FDnd5eJsonDocument> Documents;
 if (Parameters==TEXT("Cycle")){D.JsonText=D.JsonText.Replace(TEXT("\"name\":\"Invented Warrior\",\"source\":\"PHB\",\"edition\""),TEXT("\"name\":\"Invented Warrior\",\"source\":\"PHB\",\"_copy\":{\"name\":\"Invented Warrior\",\"source\":\"PHB\"},\"edition\""));}
 else if (Parameters==TEXT("MissingCopy")){D.JsonText=D.JsonText.Replace(TEXT("\"_copy\":{\"name\":\"Path Gift\""),TEXT("\"_copy\":{\"name\":\"Missing Gift\""));}
 else if (Parameters==TEXT("BadLevel")){D.JsonText=D.JsonText.Replace(TEXT("\"level\":3"),TEXT("\"level\":0"));}
 else if (Parameters==TEXT("BadLink")){D.JsonText=D.JsonText.Replace(TEXT("Training|Invented Warrior||1"),TEXT("Training|Invented Warrior||99"));}
 else if (Parameters==TEXT("Duplicate")){Documents.Add(D);}
 else if (Parameters==TEXT("UnsupportedModifier")){auto F=Fluff();F.JsonText=F.JsonText.Replace(TEXT("appendArr"),TEXT("unknown"));Documents.Add(F);}
 else if (Parameters==TEXT("MalformedLater")){Documents.Add(D);D.JsonText=TEXT("{\"classFeature\":[null]}");}
 Documents.Add(D);const auto Result=FDnd5eJsonClassReader::ReadDocuments(Documents);
 TestTrue(TEXT("Failure is located and atomic"),Result.Status==EDnd5eJsonReadStatus::Failure&&Result.Records.IsEmpty()&&!Result.Diagnostics.IsEmpty()&&Result.CopiesResolved==0);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassBlueprintTest,"Dnd5e.Classes.BlueprintAndLoader",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassBlueprintTest::RunTest(const FString& Parameters)
{
 TStrongObjectPtr<UDnd5eClassCatalogObject> Catalog(NewObject<UDnd5eClassCatalogObject>());
 auto Result=UDnd5eJsonClassLibrary::BuildCatalog(Catalog.Get(),{Primary()});
 if(!TestTrue(TEXT("Blueprint-owned catalog builds"),Result.Status==EDnd5eJsonReadStatus::Success)){return false;}
 UFunction* Fn=Catalog->FindFunction(TEXT("TryGetRecord"));if(!TestNotNull(TEXT("Reflected retrieval exists"),Fn)){return false;}
 FStructOnScope Frame(Fn);*FindFProperty<FStructProperty>(Fn,TEXT("Id"))->ContainerPtrToValuePtr<FDnd5eRecordId>(Frame.GetStructMemory())=Result.Records[0].Header.RecordId;
 Catalog->ProcessEvent(Fn,Frame.GetStructMemory());
 TestTrue(TEXT("Reflected copy-out returns the selected class"),FindFProperty<FBoolProperty>(Fn,TEXT("ReturnValue"))->GetPropertyValue_InContainer(Frame.GetStructMemory())&&FindFProperty<FStructProperty>(Fn,TEXT("Out"))->ContainerPtrToValuePtr<FDnd5eClassRecord>(Frame.GetStructMemory())->Header.DisplayName==TEXT("Invented Warrior"));
 const FString Root=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/ClassTests"),FGuid::NewGuid().ToString(EGuidFormats::Digits)));
 IFileManager::Get().MakeDirectory(*Root,true);ON_SCOPE_EXIT{IFileManager::Get().DeleteDirectory(*Root,false,true);};
 FFileHelper::SaveStringToFile(TEXT("{\"fixture\":\"classes.json\"}"),*FPaths::Combine(Root,TEXT("index.json")));
 FFileHelper::SaveStringToFile(Primary().JsonText,*FPaths::Combine(Root,TEXT("classes.json")));
 Result=UDnd5eJsonClassLibrary::LoadCatalog(Catalog.Get(),Root,TEXT("classes-test"),false);
 TestTrue(TEXT("Explicit indexed file loading succeeds"),Result.Status==EDnd5eJsonReadStatus::Success&&Catalog->GetRecordCount()==7);
 FFileHelper::SaveStringToFile(TEXT("{\"fixture\":\"../outside.json\"}"),*FPaths::Combine(Root,TEXT("index.json")));
 Result=UDnd5eJsonClassLibrary::LoadCatalog(Catalog.Get(),Root,TEXT("classes-test"),false);
 TestTrue(TEXT("Traversal fails without replacing the catalog"),Result.Status==EDnd5eJsonReadStatus::Failure&&Catalog->GetRecordCount()==7);return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassLocalTest,"Dnd5e.Classes.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassLocalTest::RunTest(const FString& Parameters)
{
 FString Root;if(!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eClassesRoot="),Root)){AddInfo(TEXT("No supplied class directory; synthetic cases remain portable."));return true;}
 TStrongObjectPtr<UDnd5eClassCatalogObject> Catalog(NewObject<UDnd5eClassCatalogObject>());
 const auto Result=UDnd5eJsonClassLibrary::LoadCatalog(Catalog.Get(),Root,TEXT("local-classes"),true);
 if(!TestTrue(TEXT("Indexed source classes import"),Result.Status==EDnd5eJsonReadStatus::Success))
 {for(const auto& D:Result.Diagnostics){if(D.Severity==EDnd5eDiagnosticSeverity::Error){AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message);}}return false;}
 TestEqual(TEXT("All primary records"),Result.Records.Num(),2536);TestEqual(TEXT("Primary copy declarations"),Result.CopiesResolved,199);
 const struct{FGameplayTag Category;int32 Count;} Counts[]={{Dnd5e::Category::Class,30},{Dnd5e::Category::Subclass,330},{Dnd5e::Category::ClassFeature,677},{Dnd5e::Category::SubclassFeature,1499}};
 for(const auto& C:Counts){TestEqual(*C.Category.ToString(),Catalog->QueryIds(TEXT("local-classes"),C.Category).Num(),C.Count);}
 int32 Resolved=0,Missing=0,Preserved=0;
 for(const auto& R:Result.Records)
 {
  Preserved+=R.PreservedFields.Num();
  for(const auto& Link:R.Features){FDnd5eClassRecord Target;if(Catalog->TryGetRecord(Link.TargetId,Target)){++Resolved;}else{++Missing;}}
 }
 const struct { const TCHAR* Name;int32 Count; } Grants[]={{TEXT("PrimaryAbilities"),13},{TEXT("StartingProficiencies"),27},{TEXT("Multiclassing"),26},{TEXT("OptionalFeatures"),22},{TEXT("Feats"),14},{TEXT("MasteryFlag"),5},{TEXT("MasteryProgression"),5},{TEXT("Equipment"),27},{TEXT("AdditionalSpells"),213},{TEXT("OtherSources"),99},{TEXT("Reprinted"),2},{TEXT("FixedKnownSpells"),2},{TEXT("AllowLowerLevel"),2}};
 TMap<FString,int32> Typed;
 for (const auto& R:Result.Records)
 {
  if (R.bHasStartingEquipment) { ++Typed.FindOrAdd(TEXT("Equipment")); }
  if (!R.AdditionalSpells.IsEmpty()) { ++Typed.FindOrAdd(TEXT("AdditionalSpells")); }
  if (!R.OtherSources.IsEmpty()) { ++Typed.FindOrAdd(TEXT("OtherSources")); }
  if (R.bHasIsReprinted) { ++Typed.FindOrAdd(TEXT("Reprinted")); }
  if (!R.FixedKnownSpells.IsEmpty()) { ++Typed.FindOrAdd(TEXT("FixedKnownSpells")); }
  if (R.bHasFixedSpellsAllowLowerLevel) { ++Typed.FindOrAdd(TEXT("AllowLowerLevel")); }
  if (!R.PrimaryAbilities.IsEmpty()) { ++Typed.FindOrAdd(TEXT("PrimaryAbilities")); }
  if (R.bHasStartingProficiencies) { ++Typed.FindOrAdd(TEXT("StartingProficiencies")); }
  if (R.bHasMulticlassing) { ++Typed.FindOrAdd(TEXT("Multiclassing")); }
  if (R.bHasItemMasteries) { ++Typed.FindOrAdd(TEXT("MasteryFlag")); }
  for (const auto& C:{Dnd5e::Category::OptionalFeature.GetTag(),Dnd5e::Category::Feat.GetTag(),Dnd5e::Category::ItemMastery.GetTag()})
  {
   if (R.GrantProgressions.ContainsByPredicate([C](const auto& G){return G.Category==C;}))
   { ++Typed.FindOrAdd(C==Dnd5e::Category::Feat?TEXT("Feats"):C==Dnd5e::Category::ItemMastery?TEXT("MasteryProgression"):TEXT("OptionalFeatures")); }
  }
 }
 for (const auto& G:Grants) { TestEqual(*FString::Printf(TEXT("Typed source declaration coverage: %s"),G.Name),Typed.FindRef(G.Name),G.Count); }
 TestEqual(TEXT("All supplied class root declarations have dedicated models"),Preserved,0);
 int32 SourceSpellSelections=0,TypedSpellSelections=0,SourceEquipmentItems=0,TypedEquipmentItems=0;
 for (const auto& R:Result.Records)
 {
  TSharedPtr<FJsonObject> Source;
  if (!TestTrue(TEXT("Assembled evidence remains parseable JSON"),FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(R.SourceRecordJson),Source)&&Source.IsValid())) { continue; }
  if (Source->HasField(TEXT("additionalSpells")))
  {
   const auto& Sets=Source->GetArrayField(TEXT("additionalSpells"));
   if (!TestEqual(TEXT("Every authored additional-spell block is represented"),R.AdditionalSpells.Num(),Sets.Num())) { continue; }
   for (int32 I=0;I<Sets.Num();++I)
   {
    TMap<FString,int32> RawUids,TypedUids;int32 RawCount=0,RawFilters=0,TypedFilters=0;
    const auto CountList=[&](const TArray<TSharedPtr<FJsonValue>>& List)
    {
     for (const auto& Entry:List)
     {
      ++RawCount;
      if (Entry->Type==EJson::String) { ++RawUids.FindOrAdd(Entry->AsString());continue; }
      const auto O=Entry->AsObject();
      if (O->HasField(TEXT("all"))) { ++RawFilters;continue; }
      const auto Choose=O->TryGetField(TEXT("choose"));
      if (Choose->Type==EJson::String) { ++RawFilters;continue; }
      for (const auto& Uid:Choose->AsObject()->GetArrayField(TEXT("from"))) { ++RawUids.FindOrAdd(Uid->AsString()); }
     }
    };
    const auto O=Sets[I]->AsObject();
    for (const TCHAR* Mode:{TEXT("known"),TEXT("innate"),TEXT("prepared"),TEXT("expanded")})
    {
     if (!O->HasField(Mode)) { continue; }
     for (const auto& Level:O->GetObjectField(Mode)->Values)
     {
      if (Level.Value->Type==EJson::Array) { CountList(Level.Value->AsArray());continue; }
      for (const auto& Usage:Level.Value->AsObject()->Values)
      {
       if (Usage.Value->Type==EJson::Array) { CountList(Usage.Value->AsArray()); }
       else { for (const auto& Count:Usage.Value->AsObject()->Values) { CountList(Count.Value->AsArray()); } }
      }
     }
    }
    for (const auto& G:R.AdditionalSpells[I].Grants)
    { if (G.bHasFilter) { ++TypedFilters; } for (const auto& Spell:G.Spells) { ++TypedUids.FindOrAdd(Spell.SourceUid); } }
    TestEqual(TEXT("Every source spell selection is typed"),R.AdditionalSpells[I].Grants.Num(),RawCount);
    TestEqual(TEXT("Every source spell filter remains a distinct selection"),TypedFilters,RawFilters);
    TestEqual(TEXT("No named spell UID is invented or omitted"),TypedUids.Num(),RawUids.Num());
    for (const auto& Uid:RawUids) { TestEqual(TEXT("Every direct or choice-list spell UID retains its exact multiplicity"),TypedUids.FindRef(Uid.Key),Uid.Value); }
    SourceSpellSelections+=RawCount;TypedSpellSelections+=R.AdditionalSpells[I].Grants.Num();
   }
  }
  if (Source->HasField(TEXT("startingEquipment")))
  {
   const auto E=Source->GetObjectField(TEXT("startingEquipment"));const auto& Groups=E->GetArrayField(TEXT("defaultData"));int32 RawItems=0,TypedItems=0;double RawCopper=0,TypedCopper=0;
   if (!TestEqual(TEXT("Every equipment choice group is represented"),R.StartingEquipment.Choices.Num(),Groups.Num())) { continue; }
   for (int32 I=0;I<Groups.Num();++I)
   {
    const auto Group=Groups[I]->AsObject();TestEqual(TEXT("Every whole-bundle alternative is represented"),R.StartingEquipment.Choices[I].Options.Num(),Group->Values.Num());
    for (const auto& Pair:Group->Values)
    {
     RawItems+=Pair.Value->AsArray().Num();
     for (const auto& Entry:Pair.Value->AsArray()) { if (Entry->Type==EJson::Object&&Entry->AsObject()->HasField(TEXT("value"))) { RawCopper+=Entry->AsObject()->GetNumberField(TEXT("value")); } }
    }
    for (const auto& Bundle:R.StartingEquipment.Choices[I].Options)
    { TypedItems+=Bundle.Items.Num();for (const auto& Item:Bundle.Items) { for (const auto& M:Item.Money) { TestTrue(TEXT("Authored equipment values retain copper units"),M.Currency==EDnd5eCurrency::Copper);TypedCopper+=M.Amount.Kind==EDnd5eNumberKind::Integer?M.Amount.Integer:M.Amount.Decimal; } } }
   }
   TestEqual(TEXT("Every bundled grant is represented"),TypedItems,RawItems);TestEqual(TEXT("Equipment currency totals agree with source values"),TypedCopper,RawCopper);
   SourceEquipmentItems+=RawItems;TypedEquipmentItems+=TypedItems;
  }
  if (Source->HasField(TEXT("otherSources"))) { TestEqual(TEXT("All citation rows retain their distinct role"),R.OtherSources.Num(),Source->GetArrayField(TEXT("otherSources")).Num()); }
 }
 TestEqual(TEXT("All declared spell selections agree with the independent source walk"),TypedSpellSelections,SourceSpellSelections);
 TestEqual(TEXT("All equipment grants agree with the independent source walk"),TypedEquipmentItems,SourceEquipmentItems);
 TMap<FString,int32> Coverage;
 for(const auto& R:Result.Records){for(const auto& P:R.PreservedFields){++Coverage.FindOrAdd(TEXT("Declaration:")+P.Field);}}
 for(const auto& D:Result.Diagnostics){if(D.Code==FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent"))){++Coverage.FindOrAdd(TEXT("OpaqueContentDiagnostic"));}}
 Coverage.Add(TEXT("PreservedDeclarationTotal"),Preserved);
 for (const auto& Pair:Typed) { Coverage.Add(TEXT("Typed:")+Pair.Key,Pair.Value); }
 Coverage.Add(TEXT("Typed:SpellSelections"),TypedSpellSelections);Coverage.Add(TEXT("Typed:EquipmentGrants"),TypedEquipmentItems);
 int32 OpaqueOwners=0;
 for (const auto& R:Result.Records)
 {
  TArray<FDnd5eContentBlock> All=R.Description;All.Append(R.LevelTables);All.Append(R.SupplementaryContent.Entries);All.Append(R.SupplementaryContent.Images);
  All.Append(R.StartingEquipment.DefaultDescription);All.Append(R.StartingEquipment.Entries);
  const auto AddInlines=[&All](const TArray<FDnd5eInlineContent>& Inlines)
  { if (Inlines.IsEmpty()) { return; } FDnd5eParagraphContent P;P.Inlines=Inlines;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);All.Add(MoveTemp(B)); };
  AddInlines(R.StartingEquipment.GoldAlternative);
  All.Append(R.MulticlassRequirements.Entries);
  for (const auto* Proficiencies:{&R.StartingProficiencies,&R.MulticlassProficiencies}) { for (const auto& G:*Proficiencies) { for (const auto& Display:G.Display) { AddInlines(Display.Display); } } }
  const auto Valid=UDnd5eContentValidationLibrary::ValidateContent(R.Header.RecordId,All);
  TestTrue(TEXT("All imported class Content validates"),Valid.bValid);
  if (Valid.Issues.ContainsByPredicate([](const auto& I){return I.Diagnostic.Code==FName(TEXT("Dnd5e.Content.Validation.OpaqueFallback"));})) { ++OpaqueOwners; }
  FDnd5eSpell Proxy;Proxy.Header=R.Header;Proxy.Description=MoveTemp(All);TArray<FDnd5eContentReferenceOccurrence> Occurrences;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Every class Content route participates in bounded reference collection"),UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Occurrences,Issues));
  TestFalse(TEXT("Reference collection finds no hidden opaque leaves"),Issues.ContainsByPredicate([](const auto& I){return I.Code==FName(TEXT("Dnd5e.Content.References.OpaqueFallback"));}));
 }
 TestEqual(TEXT("No opaque class Content owners remain"),OpaqueOwners,0);
 TestEqual(TEXT("No unsupported class source Content diagnostics remain"),Coverage.FindOrAdd(TEXT("OpaqueContentDiagnostic")),0);
 Coverage.Add(TEXT("OpaqueContentOwners"),OpaqueOwners);
 TArray<FString> Keys;Coverage.GetKeys(Keys);Keys.Sort();FString Tsv=TEXT("Kind\tCount\n");
 for(const auto& K:Keys){Tsv+=K+TEXT("\t")+FString::FromInt(Coverage[K])+TEXT("\n");}
 const FString Report=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/ClassAudit"));IFileManager::Get().MakeDirectory(*Report,true);
 FString Locations=TEXT("File\tPointer\n");
 for (const auto& D:Result.Diagnostics) { if (D.Code==FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent"))) { Locations+=D.RelativeFilePath+TEXT("\t")+D.JsonPointer+TEXT("\n"); } }
 TestTrue(TEXT("Fallback locations are reported without source passages"),FFileHelper::SaveStringToFile(Locations,*FPaths::Combine(Report,TEXT("fallback-locations.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
 TestTrue(TEXT("Coverage gaps are reported without source passages"),FFileHelper::SaveStringToFile(Tsv,*FPaths::Combine(Report,TEXT("coverage.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
 TestEqual(TEXT("All declared feature links have targets in this supplied snapshot"),Missing,0);
 AddInfo(FString::Printf(TEXT("Class audit: %d records, %d copies, %d lore attachments, %d unmatched lore, %d resolved links, %d absent link targets, %d preserved declarations."),Result.Records.Num(),Result.CopiesResolved,Result.SupplementsAttached,Result.UnmatchedSupplements,Resolved,Missing,Preserved));
 return !HasAnyErrors();
}
#endif
