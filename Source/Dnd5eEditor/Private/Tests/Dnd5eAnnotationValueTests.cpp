// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Dnd5eTestSupport.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Readers/Spells/Dnd5eJsonSpellReader.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

using namespace Dnd5eTests;

namespace
{
	FDnd5eJsonSpellReadRequest AnnotationRequest(const FString& Content)
	{
		FDnd5eJsonSpellReadRequest Request; Request.SpellIndex = 0;
		Request.Context.DatasetNamespace = TEXT("annotation-synthetic"); Request.Context.RelativeFilePath = TEXT("spells/invented.json");
		TSharedPtr<FJsonObject> Root;
		const FString Json = TEXT(R"json({"spell":[{"name":"Invented Marker","source":"SYN","level":0,"school":"V","time":[{"number":1,"unit":"action"}],"range":{"type":"point","distance":{"type":"self"}},"components":{"v":true},"duration":[{"type":"instant"}],"entries":[]}]})json");
		check(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root));
		Root->GetArrayField(TEXT("spell"))[0]->AsObject()->SetArrayField(TEXT("entries"), {MakeShared<FJsonValueString>(Content)});
		FJsonSerializer::Serialize(Root.ToSharedRef(), TJsonWriterFactory<>::Create(&Request.JsonText));
		return Request;
	}
	struct FAnnotationCase { FString Name; FString Token; FGameplayTag Kind; int32 Amount = 0; FString Display; };
	TArray<FAnnotationCase> AnnotationCases()
	{
		TArray<FAnnotationCase> Cases;
		auto Add = [&](const TCHAR* Name, const TCHAR* Token, FGameplayTag Kind, int32 Amount, const TCHAR* Display) { Cases.Add({Name, Token, Kind, Amount, Display}); };
		Add(TEXT("DC"), TEXT("{@dc 13}"), Dnd5e::Content::Annotation::DifficultyClass, 13, TEXT("DC 13"));
		Add(TEXT("DCZero"), TEXT("{@dc 0}"), Dnd5e::Content::Annotation::DifficultyClass, 0, TEXT("DC 0"));
		Add(TEXT("DCMax"), TEXT("{@dc 2147483647}"), Dnd5e::Content::Annotation::DifficultyClass, MAX_int32, TEXT("DC 2147483647"));
		Add(TEXT("DCLabel"), TEXT("{@dc 13|a marker}"), Dnd5e::Content::Annotation::DifficultyClass, 13, TEXT("DC a marker"));
		Add(TEXT("HitSigned"), TEXT("{@hit +4}"), Dnd5e::Content::Annotation::AttackRoll, 4, TEXT("+4"));
		Add(TEXT("HitUnsigned"), TEXT("{@hit 4}"), Dnd5e::Content::Annotation::AttackRoll, 4, TEXT("+4"));
		Add(TEXT("D20Negative"), TEXT("{@d20 -2}"), Dnd5e::Content::Annotation::D20Roll, -2, TEXT("-2"));
		Add(TEXT("D20Minimum"), TEXT("{@d20 -2147483648}"), Dnd5e::Content::Annotation::D20Roll, MIN_int32, TEXT("-2147483648"));
		Add(TEXT("D20Maximum"), TEXT("{@d20 +2147483647}"), Dnd5e::Content::Annotation::D20Roll, MAX_int32, TEXT("+2147483647"));
		Add(TEXT("D20Zero"), TEXT("{@d20 -0}"), Dnd5e::Content::Annotation::D20Roll, 0, TEXT("+0"));
		Add(TEXT("D20LabelName"), TEXT("{@d20 +2|a modifier|Invented check}"), Dnd5e::Content::Annotation::D20Roll, 2, TEXT("a modifier"));
		Add(TEXT("ChanceZero"), TEXT("{@chance 0}"), Dnd5e::Content::Annotation::PercentChance, 0, TEXT("0"));
		Add(TEXT("ChanceHundred"), TEXT("{@chance 100}"), Dnd5e::Content::Annotation::PercentChance, 100, TEXT("100"));
		Add(TEXT("ChanceOutcomes"), TEXT("{@chance 35|a chance|Invented check|Success|Failure}"), Dnd5e::Content::Annotation::PercentChance, 35, TEXT("a chance"));
		Add(TEXT("ChanceEmptyLabel"), TEXT("{@chance 35||Invented check|Success|Failure}"), Dnd5e::Content::Annotation::PercentChance, 35, TEXT("35"));
		const TArray<TPair<FString, FString>> Rejected = {
			{TEXT("RechargeFlagCase"), TEXT("{@recharge 5|M}")},
			{TEXT("RechargeBounds"), TEXT("{@recharge 7}")}, {TEXT("RechargeFlags"), TEXT("{@recharge 5|x}")},
			{TEXT("RechargeExtra"), TEXT("{@recharge 5|m|extra}")}, {TEXT("RechargeWrongCase"), TEXT("{@Recharge 5}")},
			{TEXT("SkillModifier"), TEXT("{@skillCheck stealth nope}")}, {TEXT("SkillMissing"), TEXT("{@skillCheck stealth}")},
			{TEXT("SymbolicUnknown"), TEXT("{@dc <$spell_dc__invented$>}")}, {TEXT("SymbolicExtra"), TEXT("{@dcYourSpellSave one|two}")},
			{TEXT("FootnoteMissing"), TEXT("{@footnote visible}")},
			{TEXT("NegativeDC"), TEXT("{@dc -1}")}, {TEXT("DCOverflow"), TEXT("{@dc 2147483648}")},
			{TEXT("DCExpression"), TEXT("{@dc 8+PB}")}, {TEXT("DCExtra"), TEXT("{@dc 13|label|extra}")},
			{TEXT("RollOverflow"), TEXT("{@hit +2147483648}")}, {TEXT("RollUnderflow"), TEXT("{@d20 -2147483649}")},
			{TEXT("SignOnly"), TEXT("{@hit +}")}, {TEXT("Decimal"), TEXT("{@d20 1.5}")},
			{TEXT("Exponent"), TEXT("{@d20 1e2}")}, {TEXT("ChanceNegative"), TEXT("{@chance -1}")},
			{TEXT("ChanceOverHundred"), TEXT("{@chance 101}")}, {TEXT("ChanceExtra"), TEXT("{@chance 35|label|name|success|failure|extra}")},
			{TEXT("EmptyArgument"), TEXT("{@dc }")}, {TEXT("WrongCase"), TEXT("{@DC 13}")},
			{TEXT("Whitespace"), TEXT("{@hit  4}")}, {TEXT("HugeMagnitude"), TEXT("{@hit 9999999999999999999999999999}")}
		};
		for (const auto& Case : Rejected) { Cases.Add({Case.Key, Case.Value, {}}); }
		return Cases;
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eAnnotationValueReadTest, "Dnd5e.Json.Annotations.NumericAndRollValues", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FDnd5eAnnotationValueReadTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const auto& Case : AnnotationCases()) { Names.Add(Case.Name); Commands.Add(Case.Name); }
}
bool FDnd5eAnnotationValueReadTest::RunTest(const FString& Parameters)
{
	const auto Cases = AnnotationCases(); const auto* Case = Cases.FindByPredicate([&](const auto& Value) { return Value.Name == Parameters; });
	if (!TestNotNull(TEXT("Known annotation case"), Case)) { return false; }
	const auto Request = AnnotationRequest(Case->Token); const auto Before = Request;
	const auto Result = FDnd5eJsonSpellReader::ReadSpell(Request);
	if (!TestEqual(TEXT("Supported or preserved token keeps spell readable"), Result.Status, EDnd5eJsonReadStatus::Success)) { return false; }
	FDnd5eParagraphContent Paragraph;
	if (!TestTrue(TEXT("Single paragraph"), Result.Spell.Description.Num() == 1 && UDnd5eContentLibrary::TryGetParagraph(Result.Spell.Description[0], Paragraph) && Paragraph.Inlines.Num() == 1)) { return false; }
	if (!Case->Kind.IsValid())
	{
		FDnd5eUnsupportedContent Unsupported;
		TestTrue(TEXT("Complete rejected token is preserved"), UDnd5eContentLibrary::TryGetUnsupportedInline(Paragraph.Inlines[0], Unsupported) && Unsupported.SourceFragment == Case->Token);
		if (TestEqual(TEXT("One located warning"), Result.Diagnostics.Num(), 1)) { TestTrue(TEXT("Controlled fallback diagnostic"), Result.Diagnostics[0].Severity == EDnd5eDiagnosticSeverity::Warning && Result.Diagnostics[0].Code == FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent")) && Result.Diagnostics[0].JsonPointer == TEXT("/spell/0/entries/0")); }
	}
	else
	{
		FDnd5eAnnotationContent Annotation;
		if (!TestTrue(TEXT("Typed annotation"), UDnd5eContentLibrary::TryGetAnnotation(Paragraph.Inlines[0], Annotation))) { return false; }
		TestEqual(TEXT("Semantic kind"), Annotation.Kind, Case->Kind);
		TestTrue(TEXT("Original token retained"), Annotation.SourceAnnotation == Case->Token && Annotation.SourceFormat == TEXT("5etools"));
		TestTrue(TEXT("Handled literal produces no diagnostic"), Result.Diagnostics.IsEmpty());
		FDnd5eTextContent TextValue;
		TestTrue(TEXT("Normalized readable label"), Annotation.Display.Num() == 1 && UDnd5eContentLibrary::TryGetInlineText(Annotation.Display[0], TextValue) && TextValue.Text == Case->Display);
		if (Case->Kind == Dnd5e::Content::Annotation::DifficultyClass)
		{
			FDnd5eNumber Value; TestTrue(TEXT("Extract DC"), UDnd5eContentLibrary::TryGetAnnotationDifficultyClass(Annotation, Value));
			TestTrue(TEXT("Typed integer DC"), Value.Kind == EDnd5eNumberKind::Integer && Value.Integer == Case->Amount && !Value.SourceLiteral.IsEmpty());
		}
		else if (Case->Kind == Dnd5e::Content::Annotation::PercentChance)
		{
			FDnd5eChanceContentValue Value; TestTrue(TEXT("Extract chance"), UDnd5eContentLibrary::TryGetAnnotationPercentChance(Annotation, Value)); TestEqual(TEXT("Exact percent"), Value.Percent, Case->Amount);
			if (Case->Name.StartsWith(TEXT("ChanceOutcomes")) || Case->Name == TEXT("ChanceEmptyLabel")) { TestTrue(TEXT("Outcome labels and roll name retained"), Value.RollName == TEXT("Invented check") && Value.Success.Num() == 1 && Value.Failure.Num() == 1); }
		}
		else
		{
			FDnd5eD20Roll Value; TestTrue(TEXT("Extract d20 or attack value"), UDnd5eContentLibrary::TryGetAnnotationD20Roll(Annotation, Value));
			TestTrue(TEXT("D20 with signed literal modifier"), Value.DieSides == 20 && Value.Modifier.Kind == EDnd5eNumberKind::Integer && Value.Modifier.Integer == Case->Amount && Case->Token.Contains(Value.Modifier.SourceLiteral));
			if (Case->Name == TEXT("D20LabelName")) { TestEqual(TEXT("Roll name retained"), Value.RollName, FString(TEXT("Invented check"))); }
		}
	}
	TestTrue(TEXT("Request is immutable"), Equal(FDnd5eJsonSpellReadRequest::StaticStruct(), &Request, &Before));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eAnnotationExtractorTest, "Dnd5e.Content.Annotation.NumericExtractorOwnership", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eAnnotationExtractorTest::RunTest(const FString& Parameters)
{
	auto Check = [&]<typename T>(FGameplayTag Kind, bool (*Extract)(const FDnd5eAnnotationContent&, T&))
	{
		FDnd5eAnnotationContent Input; Input.Kind = Kind; Input.Value = MakeStorageProbe(T::StaticStruct()); const auto Before = Input;
		T Output; TestTrue(TEXT("Correct role/value extracted"), Extract(Input, Output)); TestTrue(TEXT("Copy contains full value"), Equal(T::StaticStruct(), &Output, Input.Value.GetMemory()));
		MutateOneLeaf(T::StaticStruct(), &Output); TestTrue(TEXT("Copy owns its value"), Equal(FDnd5eAnnotationContent::StaticStruct(), &Input, &Before));
		for (const auto& Model : ModelContracts())
		{
			if (Model.Type() == T::StaticStruct()) { continue; }
			Input = Before; Input.Value = MakeStorageProbe(Model.Type()); Output = MakeStorageProbe(T::StaticStruct()).template Get<T>();
			TestFalse(TEXT("Wrong payload rejected"), Extract(Input, Output)); const T Default{}; TestTrue(TEXT("Output completely reset"), Equal(T::StaticStruct(), &Output, &Default));
		}
		for (const auto InvalidKind : {FGameplayTag{}, Dnd5e::Content::Annotation::DiceRoll.GetTag(), FGameplayTag::RequestGameplayTag(TEXT("Dnd5e.Content.Annotation"))})
		{
			Input = Before; Input.Kind = InvalidKind; Output = MakeStorageProbe(T::StaticStruct()).template Get<T>(); const T Default{};
			TestTrue(TEXT("Wrong/parent role rejected and reset"), !Extract(Input, Output) && Equal(T::StaticStruct(), &Output, &Default));
		}
		Input = Before; Input.Value.Reset(); TestFalse(TEXT("Empty storage rejected"), Extract(Input, Output));
	};
	Check(Dnd5e::Content::Annotation::DifficultyClass, &UDnd5eContentLibrary::TryGetAnnotationDifficultyClass);
	Check(Dnd5e::Content::Annotation::AttackRoll, &UDnd5eContentLibrary::TryGetAnnotationD20Roll);
	Check(Dnd5e::Content::Annotation::D20Roll, &UDnd5eContentLibrary::TryGetAnnotationD20Roll);
	Check(Dnd5e::Content::Annotation::SkillCheck, &UDnd5eContentLibrary::TryGetAnnotationD20Roll);
	Check(Dnd5e::Content::Annotation::RechargeRoll, &UDnd5eContentLibrary::TryGetAnnotationRechargeRoll);
	Check(Dnd5e::Content::Annotation::PercentChance, &UDnd5eContentLibrary::TryGetAnnotationPercentChance);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eChanceReferenceTraversalTest, "Dnd5e.Content.Annotation.ChanceReferenceTraversal", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eChanceReferenceTraversalTest::RunTest(const FString& Parameters)
{
	const auto Result = FDnd5eJsonSpellReader::ReadSpell(AnnotationRequest(TEXT("{@chance 35|{@spell Invented Label|SYN}|Invented roll|{@spell Invented Success|SYN}|{@spell Invented Failure|SYN}}")));
	if (!TestEqual(TEXT("Nested chance parses"), Result.Status, EDnd5eJsonReadStatus::Success)) { return false; }
	TArray<FDnd5eContentReferenceOccurrence> Out; TArray<FDnd5eDiagnostic> Diagnostics;
	TestTrue(TEXT("Chance outcomes are traversable"), UDnd5eSpellContentLibrary::CollectSpellReferences(Result.Spell, Out, Diagnostics));
	if (TestEqual(TEXT("Both outcomes and display references found"), Out.Num(), 3))
	{
		const FString Base = TEXT("/Description/0/Payload/Inlines/0/Payload");
		TestEqual(TEXT("Success before failure/display"), Out[0].ContentPath, Base + TEXT("/Value/Success/0/Payload"));
		TestEqual(TEXT("Failure next"), Out[1].ContentPath, Base + TEXT("/Value/Failure/0/Payload"));
		TestEqual(TEXT("Display last"), Out[2].ContentPath, Base + TEXT("/Display/0/Payload"));
	}
	FDnd5eAnnotationContent Invalid; Invalid.Kind = Dnd5e::Content::Annotation::PercentChance; Invalid.Value = FInstancedStruct::Make<FDnd5eNumber>();
	FDnd5eParagraphContent Body; Body.Inlines = {Inline(Dnd5e::Content::Inline::Annotation, Invalid)}; auto Spell = Result.Spell; Spell.Description = {Block(Dnd5e::Content::Block::Paragraph, Body)};
	TestTrue(TEXT("Mismatched chance value fails atomically"), !UDnd5eSpellContentLibrary::CollectSpellReferences(Spell, Out, Diagnostics) && Out.IsEmpty() && Diagnostics.Num() == 1);
	return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCreatureRuleAnnotationsTest, "Dnd5e.Json.Annotations.CreatureRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eCreatureRuleAnnotationsTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Token : {TEXT("{@recharge}"), TEXT("{@recharge 5}"), TEXT("{@recharge 4|m}"),
		TEXT("{@hitYourSpellAttack}"), TEXT("{@dcYourSpellSave}"), TEXT("{@dc <$spell_dc__cha$>}"),
		TEXT("{@hit <$to_hit__str$>}"), TEXT("{@skillCheck animal_handling -2|label|Handle}"),
		TEXT("{@footnote visible|A {@b nested} note|Title}"), TEXT("{@style small caps|small-caps}"),
		TEXT("{@deity Invented God|Invented Pantheon|SYN|The God}"),
		TEXT("{@cult Invented Cult|SYN}"), TEXT("{@disease Invented Illness|SYN}"),
		TEXT("{@table Invented Table|SYN}"), TEXT("{@language Invented Language|SYN}"),
		TEXT("{@reward Invented Charm|SYN}"), TEXT("{@object Invented Object|SYN}"), TEXT("{@deck Invented Deck|SYN}")})
	{
		const auto Result = FDnd5eJsonSpellReader::ReadSpell(AnnotationRequest(Token));
		if (!TestTrue(FString(TEXT("Read ")) + Token, Result.Status == EDnd5eJsonReadStatus::Success)) { continue; }
		FDnd5eParagraphContent Paragraph;
		if (!TestTrue(TEXT("One paragraph"), Result.Spell.Description.Num() == 1 &&
			UDnd5eContentLibrary::TryGetParagraph(Result.Spell.Description[0], Paragraph) && Paragraph.Inlines.Num() == 1)) { continue; }
		FDnd5eUnsupportedContent Unsupported;
		TestFalse(TEXT("Known form uses typed Content"), UDnd5eContentLibrary::TryGetUnsupportedInline(Paragraph.Inlines[0], Unsupported));
		TestTrue(TEXT("Known Content validates"), UDnd5eContentValidationLibrary::ValidateSpellContent(Result.Spell).bValid);
		const FString Text = Dnd5eBrowserText::FormatDescription(Result.Spell.Description).ToString();
		TestFalse(TEXT("Preview has no source token markup"), Text.Contains(TEXT("{@")) || Text.Contains(TEXT("<$")));
		FDnd5eAnnotationContent Annotation;
		if (UDnd5eContentLibrary::TryGetAnnotation(Paragraph.Inlines[0], Annotation))
		{
			TestEqual(TEXT("Exact annotation survives"), Annotation.SourceAnnotation, FString(Token));
			if (Annotation.Kind == Dnd5e::Content::Annotation::RechargeRoll)
			{
				FDnd5eRechargeRoll Value;
				TestTrue(TEXT("Recharge exposes its roll and success bounds"), UDnd5eContentLibrary::TryGetAnnotationRechargeRoll(Annotation, Value) &&
					Value.DieSides == 6 && Value.Maximum == 6 && Value.Minimum >= 4);
				TestEqual(TEXT("Recharge default and minimal flag"), Text,
					FString(Token).Contains(TEXT("4|m")) ? FString(TEXT("Recharge 4–6")) :
					FString(Token).Contains(TEXT("5")) ? FString(TEXT("(Recharge 5–6)")) : FString(TEXT("(Recharge 6)")));
			}
			if (Annotation.Kind == Dnd5e::Content::Annotation::SkillCheck)
			{
				FDnd5eD20Roll Value;
				TestTrue(TEXT("Skill and modifier stay separate from the display"), UDnd5eContentLibrary::TryGetAnnotationD20Roll(Annotation, Value) &&
					Value.Skill == TEXT("animal handling") && Value.Modifier.Integer == -2 && Value.RollName == TEXT("Handle") && Text == TEXT("label"));
			}
			if (FString(Token).Contains(TEXT("dcYourSpellSave")))
			{
				FDnd5eNumber Value;
				TestTrue(TEXT("Caster-dependent DC is a literal value"), UDnd5eContentLibrary::TryGetAnnotationDifficultyClass(Annotation, Value) &&
					Value.Kind == EDnd5eNumberKind::Literal && Value.SourceLiteral == TEXT("your spell save DC"));
			}
		}
		FDnd5eReferenceContent Reference;
		if (UDnd5eContentLibrary::TryGetReference(Paragraph.Inlines[0], Reference) && Reference.TargetSelector.Category == Dnd5e::Category::Deity)
		{
			const auto* Pantheon = Reference.TargetSelector.Qualifier.GetPtr<FDnd5eDeitySelector>();
			TestTrue(TEXT("Deity keeps pantheon, publication and authored display separately"),
				Pantheon && Pantheon->Pantheon == TEXT("Invented Pantheon") && Reference.TargetSelector.SourceId == TEXT("SYN") && Text == TEXT("The God"));
		}
	}
	return !HasAnyErrors();
}

#endif
