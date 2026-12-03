// Developed by Neko Creative Technologies

#if WITH_DEV_AUTOMATION_TESTS

#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Misc/AutomationTest.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureReader.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLoader.h"
#include "Catalog/Dnd5eCreatureCatalog.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryStatBlockTextTest, "Dnd5e.Bestiary.Editor.StatBlockText",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryStatBlockTextTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("stat-block-test");
	Document.Context.RelativeFilePath = TEXT("fixture.json");
	Document.JsonText = TEXT(R"json({"monster":[{
		"name":"Invented Scout","source":"SYN","size":["S"],"type":"fey",
		"gear":["dagger|SYN",{"item":"spear|SYN","quantity":6},{"item":"viol|ALT","displayName":"Violin <fine> & old"}],"cr":"1/4","environment":["forest","hill"],"referenceSources":["SYN-REF"],
		"alignment":["NY","C","E","NX","L"],
		"ac":[0,{"special":"variable shell"},{"ac":15,"condition":"while glowing"}],
		"hp":{"average":0,"formula":"1d4"},
		"speed":{"walk":20,"fly":{"number":30,"condition":"while lit"}},
		"str":7,"dex":14,"con":10,"int":10,"wis":10,"cha":10,
		"save":{"str":"-2"},"skill":{"stealth":"+6"},
		"resist":[{"resist":["cold","fire"],"preNote":"only","note":"while shielded"}],
		"action":[{"name":"Gleam <test>","entries":["{@b Light {@i & shade.\nAgain.}} {@i Calm.}"]}],
		"spellcasting":[{"name":"Lantern Magic","hidden":["will"],"will":["Hidden group entry"],
			"daily":{"1e":[{"entry":"Hidden individual entry","hidden":true},"Visible daily entry"]},
			"spells":{"3":{"lower":1,"slots":0,"spells":["Visible level entry"]}}}]
	}]})json");
	const auto Result = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Scout"), TEXT("SYN"));
	if (!TestTrue(TEXT("Synthetic fixture reads successfully"), Result.Status == EDnd5eJsonReadStatus::Success))
	{
		for (const auto& Diagnostic : Result.Diagnostics) { AddError(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
		return false;
	}

	const auto Card = Dnd5eBestiaryStatBlockText::Build(Result.Creature);
	TestTrue(TEXT("Gear preserves order, exact identity, authored display name, and quantity"),
		Result.Creature.Gear.Num() == 3 &&
		Result.Creature.Gear[0].ItemName == TEXT("dagger") && Result.Creature.Gear[0].Quantity == 1 &&
		Result.Creature.Gear[1].ItemName == TEXT("spear") && Result.Creature.Gear[1].Quantity == 6 &&
		Result.Creature.Gear[2].ItemName == TEXT("viol") && Result.Creature.Gear[2].SourceId == TEXT("ALT") &&
		Result.Creature.Gear[2].DisplayName == TEXT("Violin <fine> & old"));
	TestTrue(TEXT("Gear markup escapes authored names"),
		Card.FactsMarkup.ToString().Contains(TEXT("dagger (SYN), 6 x spear (SYN), Violin &lt;fine&gt; &amp; old (ALT)")));
	const auto CheckInvalidGear = [this, &Document](const TCHAR* Original, const TCHAR* Replacement, const TCHAR* Pointer)
	{
		FDnd5eJsonDocument Invalid = Document;
		Invalid.JsonText = Invalid.JsonText.Replace(Original, Replacement);
		const auto InvalidResult = FDnd5eJsonCreatureReader::ReadCreature(Invalid, TEXT("Invented Scout"), TEXT("SYN"));
		TestTrue(TEXT("Malformed gear fails at the entry or field"), InvalidResult.Status != EDnd5eJsonReadStatus::Success &&
			InvalidResult.Diagnostics.ContainsByPredicate([Pointer](const auto& Diagnostic) { return Diagnostic.JsonPointer == Pointer; }));
	};
	CheckInvalidGear(TEXT("dagger|SYN"), TEXT("dagger"), TEXT("/monster/0/gear/0"));
	CheckInvalidGear(TEXT("\"quantity\":6"), TEXT("\"quantity\":0"), TEXT("/monster/0/gear/1/quantity"));
	const auto* Actions = Card.Sections.FindByPredicate([](const auto& Section)
	{
		return Section.Heading.ToString() == TEXT("Actions");
	});
	TestTrue(TEXT("Action markup escapes source text and preserves nested and multiline emphasis"),
		Actions && Actions->BodyMarkup.ToString() ==
			TEXT("<EntryName>Gleam &lt;test&gt;</>. <ContentBold>Light </><ContentBoldItalic>&amp; shade.</>\n<ContentBoldItalic>Again.</> <ContentItalic>Calm.</>"));
	TestTrue(TEXT("The plain description keeps the same wording without markup"),
		Actions && Actions->Body.ToString() == TEXT("Gleam <test>. Light & shade.\nAgain. Calm.") &&
		Dnd5eBrowserText::FormatDescription(Result.Creature.Actions[0].Entries).ToString() ==
			TEXT("Light & shade.\nAgain. Calm."));
	const FString Text = Dnd5eBestiaryStatBlockText::Format(Result.Creature).ToString();
	const auto Check = [this, &Text](const TCHAR* Expected)
	{
		TestTrue(FString::Printf(TEXT("Card contains %s"), Expected), Text.Contains(Expected, ESearchCase::CaseSensitive));
	};
	Check(TEXT("Small fey, any non-good alignment"));
	Check(TEXT("Armor Class  0, variable shell, 15 while glowing"));
	Check(TEXT("Hit Points  0 (1d4)"));
	Check(TEXT("Speed  20 ft, fly 30 ft while lit"));
	Check(TEXT("STR 7 (-2)    DEX 14 (+2)"));
	Check(TEXT("Saving Throws  Strength -2"));
	Check(TEXT("Skills  Stealth +6"));
	Check(TEXT("Challenge  1/4 (50 XP)"));
	Check(TEXT("Proficiency Bonus  +2"));
	Check(TEXT("Environment  forest, hill"));
	Check(TEXT("Referenced in  SYN-REF"));

	auto Override = Result.Creature;
	Override.ChallengeRating.bHasXp = true;
	Override.ChallengeRating.Xp = 0;
	Override.ProficiencyNote = TEXT("Varies by form");
	const FString OverrideText = Dnd5eBestiaryStatBlockText::Format(Override).ToString();
	TestTrue(TEXT("Authored zero XP and proficiency wording override defaults"),
		OverrideText.Contains(TEXT("Challenge  1/4 (0 XP)")) && OverrideText.Contains(TEXT("Proficiency Bonus  Varies by form")));

	Check(TEXT("Damage Resistances  only cold, fire while shielded"));
	Check(TEXT("Daily (1 each)  Visible daily entry"));
	Check(TEXT("Levels 1-3 (0 slots)  Visible level entry"));
	TestFalse(TEXT("Hidden spell groups and entries are omitted"), Text.Contains(TEXT("Hidden group entry")) || Text.Contains(TEXT("Hidden individual entry")));
	const FString Empty = Dnd5eBestiaryStatBlockText::Format(FDnd5eCreature{}).ToString();
	TestFalse(TEXT("Missing gear is omitted"), Empty.Contains(TEXT("Gear")));
	TestFalse(TEXT("Missing fields do not invent numeric values"), Empty.Contains(TEXT("Armor Class")) || Empty.Contains(TEXT("Hit Points")) || Empty.Contains(TEXT("STR")));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryCombatLabelTest, "Dnd5e.Bestiary.Editor.CombatLabels",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryCombatLabelTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("combat-label-test");
	Document.Context.RelativeFilePath = TEXT("creatures.json");
	Document.JsonText = TEXT(R"json({"monster":[{
		"name":"Invented Guard","source":"SYN","size":["M"],"type":"humanoid","action":[
			{"name":"Legacy","entries":["{@atk mw} {@hit 2} to hit. {@h}2 ({@damage 1d4}) damage."]},
			{"name":"Revised","entries":["{@atkr m,r} {@hit 3}. {@actSave dex} {@dc 12}. {@actSaveFail 2} Prone. {@actSaveSuccess} Safe."]},
			{"name":"Unknown","entries":["Prefix {@inventedToken payload} suffix."]}
		]
	}]})json");
	const auto Result = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Guard"), TEXT("SYN"));
	if (!TestTrue(TEXT("Combat fixture converts"), Result.Status == EDnd5eJsonReadStatus::Success &&
		Result.Creature.Actions.Num() == 3 && Result.Creature.Actions[0].Entries.Num() == 1))
	{
		for (const auto& Diagnostic : Result.Diagnostics) { AddError(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
		return false;
	}

	const auto& Actions = Result.Creature.Actions;
	TestEqual(TEXT("Legacy attack preserves hit and damage spacing"), Dnd5eBrowserText::FormatDescription(Actions[0].Entries).ToString(),
		FString(TEXT("Melee Weapon Attack: +2 to hit. Hit: 2 (1d4) damage.")));
	TestEqual(TEXT("Revised attack and save labels display with the DC"), Dnd5eBrowserText::FormatDescription(Actions[1].Entries).ToString(),
		FString(TEXT("Melee or Ranged Attack Roll: +3. Dexterity Saving Throw: DC 12. Second Failure: Prone. Success: Safe.")));
	TestEqual(TEXT("Unrecognized text still appears in the shared preview"), Dnd5eBrowserText::FormatDescription(Actions[2].Entries).ToString(),
		FString(TEXT("Prefix {@inventedToken payload} suffix.")));

	FDnd5eParagraphContent Paragraph;
	FDnd5eFormattedContent AttackLabel;
	TestTrue(TEXT("The reader preserves the exact token on typed italic content"),
		UDnd5eContentLibrary::TryGetParagraph(Actions[0].Entries[0], Paragraph) && !Paragraph.Inlines.IsEmpty() &&
		UDnd5eContentLibrary::TryGetFormatted(Paragraph.Inlines[0], AttackLabel) &&
		AttackLabel.SourceFormat == TEXT("5etools") && AttackLabel.SourceReference == TEXT("{@atk mw}") &&
		AttackLabel.Formatting.HasTagExact(Dnd5e::Content::Formatting::Italic));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLegendaryGroupLocalTest, "Dnd5e.Bestiary.Local.LegendaryGroups",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eLegendaryGroupLocalTest::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eBestiaryRoot="), Root)) { return true; }
	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Root;
	Request.DatasetNamespace = TEXT("legendary-group-local");
	Request.TemplateFile = TEXT("template.json");
	Request.bUseLoreIndex = true;
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("The full local catalog publishes with groups and lore"), Loaded.Status == EDnd5eJsonReadStatus::Success))
	{
		for (const auto& D : Loaded.Diagnostics)
		{
			if (D.Severity == EDnd5eDiagnosticSeverity::Error) { AddInfo(D.RelativeFilePath + TEXT(" ") + D.JsonPointer + TEXT(" ") + D.Message); }
		}
		for (const auto& Report : Loaded.Documents)
		{
			for (const auto& Row : Report.Rows)
			{
				for (const auto& D : Row.Diagnostics)
				{
					if (D.Severity == EDnd5eDiagnosticSeverity::Error) { AddError(D.RelativeFilePath + TEXT(" ") + D.JsonPointer + TEXT(" ") + D.Message); }
				}
			}
		}
		return false;
	}

	int32 References = 0;
	int32 Resolved = 0;
	int32 Generated = 0;
	int32 Snapshots = 0;
	int32 Audio = 0;
	int32 AlternateTokens = 0;
	for (const auto& Id : Catalog.QueryCreatureIds({}))
	{
		FDnd5eCreature Creature;
		if (!Catalog.TryGetCreature(Id, Creature)) { AddError(TEXT("Published creature is unavailable.")); continue; }
		Snapshots += !Creature.SourceRecordJson.IsEmpty() ? 1 : 0;
		Audio += Creature.SoundClip.Kind != EDnd5eMediaReferenceKind::Unspecified ? 1 : 0;
		AlternateTokens += Creature.AlternateTokens.Num();
		if (Creature.VersionOf.Category.IsValid())
		{
			++Generated;
			FDnd5eCreature Base;
			TestTrue(TEXT("Generated version links to a published base"), Catalog.TryGetCreature(Creature.VersionOf, Base));
		}
		if (!Creature.LegendaryGroup.Name.IsEmpty())
		{
			++References;
			Resolved += Creature.LegendaryGroup.bHasDefinition ? 1 : 0;
		}
	}
	AddInfo(FString::Printf(TEXT("Assembled catalog: %d legendary group references, %d resolved, %d unresolved."),
		References, Resolved, References - Resolved));

	AddInfo(FString::Printf(TEXT("Published coverage: %d creatures, %d generated versions, %d source snapshots, %d audio references, %d alternate tokens."),
		Loaded.CreatureCount, Generated, Snapshots, Audio, AlternateTokens));
	TestEqual(TEXT("Every published record retains its complete assembled source"), Snapshots, Loaded.CreatureCount);
	TestTrue(TEXT("The local snapshot includes generated versions"), Generated > 0);
	TestTrue(TEXT("All assembled legendary group references resolve"), References > 0 && References == Resolved);
	FDnd5eCreatureQuery VersionQuery;
	VersionQuery.Name = TEXT("Umbraxakar");
	VersionQuery.SourceId = TEXT("WDMM");
	const auto VersionIds = Catalog.QueryCreatureIds(VersionQuery);
	FDnd5eCreature Umbraxakar;
	if (TestTrue(TEXT("Find the creature that references the Bronze Dragon version"),
		VersionIds.Num() == 1 && Catalog.TryGetCreature(VersionIds[0], Umbraxakar)))
	{
		const auto& Group = Umbraxakar.LegendaryGroup;
		TestTrue(TEXT("Umbraxakar receives the exact resolved version and its template blocks"),
			Group.bHasDefinition && Group.Name == TEXT("Shadow Dragon (Bronze Dragon)") && Group.SourceId == TEXT("MM") &&
			Group.LairActions.ContainsByPredicate([](const FDnd5eContentBlock& Block)
			{
				return Block.Metadata.RelativeFilePath == TEXT("template.json");
			}) && !Group.RegionalEffects.IsEmpty());
	}

	for (const TCHAR* Source : {TEXT("MM"), TEXT("XMM")})
	{
		FDnd5eCreatureQuery Query;
		Query.Name = TEXT("Aboleth");
		Query.SourceId = Source;
		const auto Ids = Catalog.QueryCreatureIds(Query);
		FDnd5eCreature Creature;
		TestTrue(TEXT("The Aboleth joins its own source-specific group"),
			Ids.Num() == 1 && Catalog.TryGetCreature(Ids[0], Creature) &&
			Creature.LegendaryGroup.bHasDefinition && Creature.LegendaryGroup.SourceId == Source &&
			Dnd5eBestiaryStatBlockText::Format(Creature).ToString().Contains(TEXT("Regional Effects")));
		if (FString(Source) == TEXT("MM"))
		{
			TestTrue(TEXT("The legacy Aboleth card shows lair actions"),
				Dnd5eBestiaryStatBlockText::Format(Creature).ToString().Contains(TEXT("Lair Actions")));
		}
	}
	return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryVariantsTest, "Dnd5e.Bestiary.Reader.Variants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryVariantsTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("variant-test");
	Document.Context.RelativeFilePath = TEXT("fixtures/variants.json");
	Document.JsonText = TEXT(R"json({"monster":[
		{"name":"Invented Scout","source":"SYN","size":["S"],"type":"fey","environment":["forest"],"referenceSources":["REF"],
		 "variant":[
			{"type":"variant","name":"Bright <form>","source":"ALT","page":12,
			 "entries":["{@b Bright {@i & bold.}}"],"_version":{"name":"Bright Scout"},"token":{"name":"Other","source":"ALT"}},
			{"type":"inset","name":"Quiet Form","page":"Appendix A","entries":["A quieter form."]}
		 ]},
		{"name":"Inherited Scout","source":"SYN","_copy":{"name":"Invented Scout","source":"SYN","_preserve":{"variant":true}}},
		{"name":"Ordinary Copy","source":"SYN","_copy":{"name":"Invented Scout","source":"SYN"}}
	]})json");
	const auto Result = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Scout"), TEXT("SYN"));
	if (!TestTrue(TEXT("Both authored variant forms read"), Result.Status == EDnd5eJsonReadStatus::Success &&
		Result.Creature.Variants.Num() == 2))
	{
		for (const auto& D : Result.Diagnostics) { AddError(D.JsonPointer + TEXT(" ") + D.Message); }
		return false;
	}
	const auto& Variants = Result.Creature.Variants;
	TestTrue(TEXT("Order, source type, title, source and numeric citation are retained"),
		Variants[0].Name == TEXT("Bright <form>") && Variants[0].SourceType == TEXT("variant") &&
		Variants[0].Origin.SourceId == TEXT("ALT") && Variants[0].Origin.Page.Kind == EDnd5ePageReferenceKind::Number &&
		Variants[0].Origin.Page.Number == 12 && Variants[1].SourceType == TEXT("inset"));
	TestTrue(TEXT("Text pages and omitted sources remain distinct"),
		Variants[1].Origin.SourceId.IsEmpty() && Variants[1].Origin.Page.Kind == EDnd5ePageReferenceKind::Text &&
		Variants[1].Origin.Page.Text == TEXT("Appendix A"));
	TestTrue(TEXT("Variant location and deferred version and token metadata are retained"),
		Variants[0].Origin.RelativeFilePath == Document.Context.RelativeFilePath &&
		Variants[0].Origin.JsonPointer == TEXT("/monster/0/variant/0") &&
		Variants[0].Origin.AdditionalMetadataJson.Contains(TEXT("_version")) &&
		Variants[0].Origin.AdditionalMetadataJson.Contains(TEXT("token")));

	const auto Card = Dnd5eBestiaryStatBlockText::Build(Result.Creature);
	if (TestEqual(TEXT("Each variant has a section"), Card.Sections.Num(), 2))
	{
		TestEqual(TEXT("The authored heading stays plain"), Card.Sections[0].Heading.ToString(), FString(TEXT("Variant — Bright <form>")));
		TestTrue(TEXT("Variant citation and nested emphasis use the shared renderer"),
			Card.Sections[0].Body.ToString().Contains(TEXT("ALT p. 12")) &&
			Card.Sections[0].BodyMarkup.ToString().Contains(TEXT("<ContentBoldItalic>&amp; bold.</>")));
		TestTrue(TEXT("The second variant retains its text citation"), Card.Sections[1].Body.ToString().Contains(TEXT("p. Appendix A")));
	}
	const FString Preview = Dnd5eBestiaryStatBlockText::Format(Result.Creature).ToString();
	TestTrue(TEXT("Variants precede Environment, which precedes References"),
		Preview.Find(TEXT("Quiet Form")) < Preview.Find(TEXT("Environment")) &&
		Preview.Find(TEXT("Environment")) < Preview.Find(TEXT("Referenced in")));

	const TArray<FDnd5eJsonDocument> Documents{Document};
	const auto Batch = FDnd5eJsonCreatureReader::ReadDocuments(Documents);
	TestTrue(TEXT("Preserve-enabled copies inherit both ordered variants"), Batch.Creatures.Num() == 3 &&
		Batch.Creatures[1].Variants.Num() == 2 && Batch.Creatures[1].Variants[1].Name == TEXT("Quiet Form"));
	TestTrue(TEXT("Copies follow the existing variant preserve policy"), Batch.Creatures.Num() == 3 &&
		Batch.Creatures[2].Variants.IsEmpty());

	for (const TCHAR* Value : {TEXT("null"), TEXT("[]")})
	{
		Document.JsonText = FString::Printf(TEXT(R"({"monster":[{"name":"Empty","source":"SYN","size":["S"],"type":"fey","variant":%s}]})"), Value);
		const auto Empty = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Empty"), TEXT("SYN"));
		TestTrue(TEXT("Null and empty arrays produce no variant sections"), Empty.Status == EDnd5eJsonReadStatus::Success &&
			Empty.Creature.Variants.IsEmpty() && Dnd5eBestiaryStatBlockText::Build(Empty.Creature).Sections.IsEmpty());
	}
	const auto CheckFailure = [this, &Document](const TCHAR* Value, const TCHAR* Pointer)
	{
		Document.JsonText = FString::Printf(TEXT(R"({"monster":[{"name":"Invalid","source":"SYN","size":["S"],"type":"fey","variant":%s}]})"), Value);
		const auto Invalid = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invalid"), TEXT("SYN"));
		TestTrue(TEXT("Malformed variants fail atomically with the exact field location"),
			Invalid.Status == EDnd5eJsonReadStatus::Failure && Invalid.Creature.Header.DisplayName.IsEmpty() &&
			Invalid.Diagnostics.ContainsByPredicate([Pointer](const auto& D) { return D.JsonPointer == Pointer; }));
	};
	CheckFailure(TEXT("42"), TEXT("/monster/0/variant"));
	CheckFailure(TEXT("[null]"), TEXT("/monster/0/variant/0"));
	CheckFailure(TEXT(R"([{"type":"variant","name":"Invalid","entries":42}])"), TEXT("/monster/0/variant/0/entries"));
	CheckFailure(TEXT(R"([{"type":"inset","name":"Invalid","entries":[],"source":42}])"), TEXT("/monster/0/variant/0/source"));
	CheckFailure(TEXT(R"([{"type":"variant","name":"Invalid","entries":[],"page":-1}])"), TEXT("/monster/0/variant/0/page"));
	return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryMetadataTest, "Dnd5e.Bestiary.Reader.Metadata",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryMetadataTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("metadata-test");
	Document.Context.RelativeFilePath = TEXT("creatures.json");
	Document.JsonText = TEXT(R"json({"monster":[{
		"name":"Invented Herald","source":"SYN","size":["M"],"type":"fey","alignment":["N"],
		"sizeNote":"or smaller","alignmentPrefix":"typically ","level":0,"cr":"5",
		"str":10,"dex":14,"con":10,"int":10,"wis":10,"cha":10,
		"initiative":{"proficiency":2,"advantageMode":"adv"},"treasure":["arcana"],
		"actionNote":"Requires your bonus action","action":[{"name":"Glow","entries":["A glow."]}],
		"reactionNote":"One per turn","reaction":[{"name":"Fade","entries":["A fade."]}],
		"otherSources":[{"source":"OTHER","page":"Appendix A"}],"additionalSources":[{"source":"EXTRA","page":0}],
		"srd":"Alternate Herald","srd52":false,"basicRules":true,"group":["Heralds"],"alias":["Beacon"],
		"soundClip":{"type":"internal","path":"bestiary/herald.opus"},"altArt":[{"name":"Herald","source":"ALT"}],
		"attachedItems":["orb|SYN"],"summonedBySpell":"Beacon|SYN","summonedBySpellLevel":0,
		"familiar":true,"miscTags":["Invented"],"futureField":{"keep":true}
	}]})json");
	const auto Result = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Herald"), TEXT("SYN"));
	if (!TestTrue(TEXT("Metadata fixture converts"), Result.Status == EDnd5eJsonReadStatus::Success))
	{
		for (const auto& D : Result.Diagnostics) { AddError(D.JsonPointer + TEXT(" ") + D.Message); }
		return false;
	}
	const auto& Creature = Result.Creature;
	TestTrue(TEXT("Citations retain their own source, textual page and unspecified zero page"),
		Creature.OtherSources.Num() == 1 && Creature.OtherSources[0].SourceId == TEXT("OTHER") &&
		Creature.OtherSources[0].Page.Text == TEXT("Appendix A") &&
		Creature.AdditionalSources.Num() == 1 && Creature.AdditionalSources[0].Page.Kind == EDnd5ePageReferenceKind::Unspecified);
	TestTrue(TEXT("Authored zeroes and memberships retain presence"),
		Creature.bHasLevel && Creature.Level == 0 && Creature.bHasSummonedBySpellLevel && Creature.SummonedBySpellLevel == 0 &&
		Creature.Header.Provenance[0].Memberships.Num() == 3 &&
		Creature.Header.Provenance[0].Memberships[0].AlternateName == TEXT("Alternate Herald"));
	TestTrue(TEXT("Media references retain audio and alternate token paths"),
		Creature.SoundClip.RelativePath == TEXT("bestiary/herald.opus") && Creature.AlternateTokens.Num() == 1 &&
		Creature.AlternateTokens[0].RelativePath == TEXT("bestiary/tokens/ALT/Herald.webp"));
	TestTrue(TEXT("Unmodeled source fields remain accessible"),
		Creature.Header.Provenance[0].AdditionalMetadataJson.Contains(TEXT("futureField")) &&
		Creature.Header.Provenance[0].AdditionalMetadataJson.Contains(TEXT("miscTags")));
	const FString Text = Dnd5eBestiaryStatBlockText::Format(Creature).ToString();
	TestTrue(TEXT("Classification notes and CR-based initiative are readable"),
		Text.Contains(TEXT("Medium or smaller fey, typically neutral")) &&
		Text.Contains(TEXT("Initiative  +8 (passive 23, advantage)")));
	TestTrue(TEXT("Notes, treasure and citations appear on the card"),
		Text.Contains(TEXT("Requires your bonus action")) && Text.Contains(TEXT("One per turn")) &&
		Text.Contains(TEXT("Treasure  arcana")) && Text.Contains(TEXT("OTHER p. Appendix A")) &&
		Text.Contains(TEXT("SRD 5.1 as Alternate Herald")) && !Text.Contains(TEXT("SRD 5.2")));
	for (const TCHAR* Value : {TEXT("-2"), TEXT("0"), TEXT("null")})
	{
		auto Changed = Document;
		Changed.JsonText = Changed.JsonText.Replace(TEXT(R"({"proficiency":2,"advantageMode":"adv"})"), Value);
		const auto Bonus = FDnd5eJsonCreatureReader::ReadCreature(Changed, TEXT("Invented Herald"), TEXT("SYN"));
		TestTrue(TEXT("Negative, zero and null initiative values convert"), Bonus.Status == EDnd5eJsonReadStatus::Success);
		if (FString(Value) == TEXT("null"))
		{
			TestTrue(TEXT("Explicit null initiative remains distinct"), Bonus.Creature.Initiative.Presence == EDnd5eValuePresence::ExplicitNull);
		}
		else
		{
			TestTrue(TEXT("Authored initiative bypasses derived proficiency"), Bonus.Creature.Initiative.bHasBonus &&
				Bonus.Creature.Initiative.Bonus == FCString::Atoi(Value));
		}
	}
	Document.JsonText = Document.JsonText.Replace(TEXT(R"("advantageMode":"adv")"), TEXT(R"("advantageMode":"invalid")"));
	const auto Invalid = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Herald"), TEXT("SYN"));
	TestTrue(TEXT("Invalid initiative mode fails at its own field"), Invalid.Status == EDnd5eJsonReadStatus::Failure &&
		Invalid.Diagnostics.ContainsByPredicate([](const auto& D) { return D.JsonPointer == TEXT("/monster/0/initiative/advantageMode"); }));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryVersionsTest, "Dnd5e.Bestiary.Reader.Versions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryVersionsTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("version-test");
	Document.Context.RelativeFilePath = TEXT("versions.json");
	Document.JsonText = TEXT(R"json({"monster":[{
		"name":"Invented Parent","source":"SYN","size":["S"],"type":"fey","hp":{"average":5,"formula":"1d8"},
		"trait":[{"name":"Base","entries":["Base trait."]}],"spellcasting":[{"name":"Magic","will":["Invented Cantrip"]}],
		"_versions":[
			{"name":"Stronger Parent","source":"SYN","hp":{"average":9,"formula":"2d8"},"size":"T","_mod":{"trait":{"mode":"renameArr","renames":{"rename":"Base","with":"Changed"}},"_":{"mode":"addSpells","yearly":{"1":["Invented Spell"]}}}},
			{"_abstract":{"name":"{{color}} Parent","source":"ALT"},
			 "_implementations":[{"_variables":{"color":"Blue"}},{"_variables":{"color":"Gold"}}]}
		],
		"variant":[{"type":"variant","name":"Bright Parent","entries":["Bright rule."],"_version":{"addAs":"trait"}}]
	}]})json");
	const TArray<FDnd5eJsonDocument> Documents{Document};
	const auto Base = FDnd5eJsonCreatureReader::ReadDocuments(Documents);
	TestEqual(TEXT("Existing batch reads keep base-only behavior"), Base.Creatures.Num(), 1);
	const auto Expanded = FDnd5eJsonCreatureReader::ReadDocuments(Documents, nullptr, true);
	if (!TestEqual(TEXT("Direct, templated and authored variants expand"), Expanded.Creatures.Num(), 5))
	{
		for (const auto& Report : Expanded.Documents)
		{
			for (const auto& Row : Report.Rows)
			{
				for (const auto& D : Row.Diagnostics) { AddError(D.JsonPointer + TEXT(" ") + D.Message); }
			}
		}
		return false;
	}
	TestTrue(TEXT("Base remains unchanged and versions use independent identities"),
		Expanded.Creatures[0].HitPoints.Average == 5 && Expanded.Creatures[1].HitPoints.Average == 9 &&
		Expanded.Creatures[1].VersionOf == Expanded.Creatures[0].Header.RecordId &&
		Expanded.Creatures[1].Header.RecordId != Expanded.Creatures[0].Header.RecordId &&
		Expanded.Creatures[0].Traits[0].Name == TEXT("Base") && Expanded.Creatures[1].Traits[0].Name == TEXT("Changed") &&
		Expanded.Creatures[1].Sizes[0] == EDnd5eSize::Tiny &&
		Expanded.Creatures[1].Spellcasting[0].Lists.ContainsByPredicate([](const auto& List) { return List.Group == TEXT("yearly"); }));
	TestTrue(TEXT("Template variables expand in order"), Expanded.Creatures[2].Header.DisplayName == TEXT("Blue Parent") &&
		Expanded.Creatures[3].Header.DisplayName == TEXT("Gold Parent"));
	TestTrue(TEXT("Authored variant becomes a named trait without recursively retaining its variant"),
		Expanded.Creatures[4].Traits.Num() == 2 && Expanded.Creatures[4].Traits[1].Name == TEXT("Bright Parent") &&
		Expanded.Creatures[4].Variants.IsEmpty() &&
		Expanded.Creatures[4].Header.Provenance[0].JsonPointer == TEXT("/monster/0/variant/0/_version"));
	auto InvalidDocument = Document;
	InvalidDocument.JsonText = InvalidDocument.JsonText.Replace(TEXT(R"("color":"Gold")"), TEXT(R"("unknown":"Gold")"));
	const TArray<FDnd5eJsonDocument> InvalidDocuments{InvalidDocument};
	const auto Invalid = FDnd5eJsonCreatureReader::ReadDocuments(InvalidDocuments, nullptr, true);
	TestTrue(TEXT("An unresolved version variable fails its row atomically"), Invalid.Creatures.IsEmpty() &&
		Invalid.Documents.Num() == 1 && Invalid.Documents[0].Rows.Num() == 1 &&
		Invalid.Documents[0].Rows[0].Status == EDnd5eJsonReadStatus::Failure &&
		!Invalid.Documents[0].Rows[0].Diagnostics.IsEmpty());
	return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryContentFormsTest, "Dnd5e.Bestiary.Reader.ContentForms",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryContentFormsTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("content-forms");
	Document.Context.RelativeFilePath = TEXT("forms.json");
	Document.JsonText = TEXT(R"json({"monster":[{
		"name":"Invented Keeper","source":"SYN","size":["M"],"type":"fey",
		"action":[{"name":"Breath {@recharge 5}","entries":[
			{"type":"list","style":"list-hang-subtrait","items":[
				{"type":"itemSub","name":"First","entries":["First entry."]},
				{"type":"entries","name":"Second","entries":["Second entry."]},
				{"type":"list","items":["Nested list entry."]}]},
			{"type":"variantInner","name":"Variant","entries":[
				{"type":"variantSub","name":"Nested","entries":["A nested option."]}]},
			{"type":"spellcasting","name":"Shared Magic","headerEntries":["Shared slots."],
			 "spells":{"1":{"slots":0,"spells":["{@spell Invented Spell|SYN}"]}},
			 "ability":"wis","will":["Invented innate spell"],"daily":{"2e":["Invented daily spell"]},
			 "footerEntries":["End of shared magic."]},
			{"type":"image","href":{"type":"internal","path":"bestiary/test.png"},"altText":"An invented image","expectsLightBackground":true}
		]}],
		"spellcasting":[{"name":"Magic {@recharge}","will":["Invented cantrip"]}]
	}]})json");
	const auto Result = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Keeper"), TEXT("SYN"));
	if (!TestTrue(TEXT("Nested content forms read successfully"), Result.Status == EDnd5eJsonReadStatus::Success)) { return false; }
	TestTrue(TEXT("Known forms produce no Content fallback diagnostics"),
		!Result.Diagnostics.ContainsByPredicate([](const auto& D) { return D.Code == FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent")); }));
	const auto& Creature = Result.Creature;
	if (!TestTrue(TEXT("All action entries survive"), Creature.Actions.Num() == 1 && Creature.Actions[0].Entries.Num() == 4)) { return false; }
	TestEqual(TEXT("Authored name remains available for copy matching"), Creature.Actions[0].Name, FString(TEXT("Breath {@recharge 5}")));
	FDnd5eAnnotationContent Recharge;
	TestTrue(TEXT("Recharge in the heading has the source location and typed value"),
		Creature.Actions[0].NameContent.Num() == 2 &&
		UDnd5eContentLibrary::TryGetAnnotation(Creature.Actions[0].NameContent[1], Recharge) &&
		Recharge.Kind == Dnd5e::Content::Annotation::RechargeRoll &&
		Creature.Actions[0].NameContent[1].Metadata.JsonPointer == TEXT("/monster/0/action/0/name"));
	FDnd5eListContent List;
	TestTrue(TEXT("Subordinate list entries retain their source type and both bodies"),
		UDnd5eContentLibrary::TryGetList(Creature.Actions[0].Entries[0], List) &&
		List.Items.Num() == 3 && List.Items[0].Metadata.SourceType == TEXT("itemSub") &&
		List.Presentation.HasTagExact(Dnd5e::Content::Presentation::HangingList));
	FDnd5eListContent NestedList;
	TestTrue(TEXT("Nested list items retain a typed list body"), List.Items.Num() == 3 && List.Items[2].Blocks.Num() == 1 &&
		UDnd5eContentLibrary::TryGetList(List.Items[2].Blocks[0], NestedList) && NestedList.Items.Num() == 1);
	FDnd5eImageContent Image;
	TestTrue(TEXT("Artwork background hint is typed"),
		UDnd5eContentLibrary::TryGetImage(Creature.Actions[0].Entries[3], Image) &&
		Image.Presentation.HasTagExact(Dnd5e::Content::Presentation::ExpectsLightBackground) && Image.AltText == TEXT("An invented image"));
	const FString Preview = Dnd5eBestiaryStatBlockText::Format(Creature).ToString();
	TestTrue(TEXT("Headings and nested spell lists display readable values"),
		Preview.Contains(TEXT("Breath (Recharge 5–6)")) && Preview.Contains(TEXT("Magic (Recharge 6)")) &&
		Preview.Contains(TEXT("First entry.")) && Preview.Contains(TEXT("Second entry.")) && Preview.Contains(TEXT("Nested list entry.")) &&
		Preview.Contains(TEXT("Level 1 (0 slots)")) && Preview.Contains(TEXT("Invented Spell")) &&
		Preview.Contains(TEXT("End of shared magic.")) && Preview.Contains(TEXT("Daily (2 each)")) &&
		Preview.Contains(TEXT("Invented innate spell")) && Preview.Contains(TEXT("Invented daily spell")) && !Preview.Contains(TEXT("{@recharge")));
	FDnd5eSpell Validation;
	Validation.Description = Creature.Actions[0].Entries;
	TestTrue(TEXT("The converted nested blocks validate"), UDnd5eContentValidationLibrary::ValidateSpellContent(Validation).bValid);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryPresentationHintsTest, "Dnd5e.Bestiary.Presentation.SharedHints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryPresentationHintsTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument Document;
	Document.Context.DatasetNamespace = TEXT("presentation-hints");
	Document.Context.RelativeFilePath = TEXT("presentation.json");
	Document.JsonText = TEXT(R"json({"monster":[{"name":"Invented Scribe","source":"SYN","size":["S"],"type":"fey","action":[{"name":"Notes","entries":[
		"{@style Abc <&>|small-caps} {@b {@style Def|small-caps}} {@i {@style Ghi|small-caps}} {@b {@i {@style Jkl|small-caps}}}",
		{"type":"list","style":"list-decimal","start":3,"items":["Decimal first","Decimal second"]},
		{"type":"list","style":"list-lower-roman","start":4,"items":["Lower roman"]},
		{"type":"list","style":"list-upper-roman","start":9,"items":["Upper roman"]},
		{"type":"list","style":"list-no-bullets","items":["Unmarked"]},
		{"type":"list","style":"list-hang-subtrait","items":[{"type":"item","name":"Label.","entry":"Hanging body"}]},
		{"type":"table","caption":"Readings","colLabels":["Roll","Result"],"rows":[[{"type":"cell","roll":{"min":1,"max":2}},"A result"]],"footnotes":["Footnote."]}
	]}]}]})json");
	const auto Result = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Invented Scribe"), TEXT("SYN"));
	if (!TestTrue(TEXT("The presentation fixture reads"), Result.Status == EDnd5eJsonReadStatus::Success))
	{
		for (const auto& Diagnostic : Result.Diagnostics) { AddError(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
		return false;
	}
	const auto& Blocks = Result.Creature.Actions[0].Entries;
	const FString Plain = Dnd5eBrowserText::FormatDescription(Blocks).ToString();
	const FString Rich = Dnd5eBrowserText::FormatRichDescription(Blocks).ToString();
	TestTrue(TEXT("Plain output and source preserve authored case"), Plain.StartsWith(TEXT("Abc <&> Def Ghi Jkl")) &&
		Document.JsonText.Contains(TEXT("Abc <&>")));
	TestTrue(TEXT("Small caps reduce lowercase runs and preserve nested emphasis"),
		Rich.Contains(TEXT("A<ContentSmallCaps>BC</> &lt;&amp;&gt;")) &&
		Rich.Contains(TEXT("<ContentSmallCapsBold>EF</>")) &&
		Rich.Contains(TEXT("<ContentSmallCapsItalic>HI</>")) &&
		Rich.Contains(TEXT("<ContentSmallCapsBoldItalic>KL</>")));
	TestTrue(TEXT("List markers preserve authored style and start"),
		Plain.Contains(TEXT("3. Decimal first")) && Plain.Contains(TEXT("4. Decimal second")) &&
		Plain.Contains(TEXT("iv. Lower roman")) && Plain.Contains(TEXT("IX. Upper roman")) &&
		!Plain.Contains(TEXT("\u2022 Unmarked")) && !Plain.Contains(TEXT("\u2022 Label.")) &&
		Rich.Contains(TEXT("<ContentBold>Label.</> Hanging body")));
	TestTrue(TEXT("Typed tables display headers, ranges, cells and footnotes"),
		Plain.Contains(TEXT("Roll | Result")) && Plain.Contains(TEXT("1-2 | A result")) &&
		Plain.Contains(TEXT("Footnote.")) && !Plain.Contains(TEXT("See typed details")));
	FDnd5eListContent LargeStart;
	LargeStart.MarkerStyle = EDnd5eListMarkerStyle::UpperRoman;
	LargeStart.StartIndex = MAX_int32;
	LargeStart.Items.SetNum(2);
	FDnd5eContentBlock ListBlock;
	ListBlock.Kind = Dnd5e::Content::Block::List;
	ListBlock.Payload = FInstancedStruct::Make<FDnd5eListContent>(LargeStart);
	TestTrue(TEXT("Large numbered starts remain bounded without signed overflow"),
		Dnd5eBrowserText::FormatDescription({ListBlock}).ToString().Contains(TEXT("2147483648.")));
	FDnd5eTableContent LargeTable;
	LargeTable.Rows.SetNum(257);
	FDnd5eContentBlock TableBlock;
	TableBlock.Kind = Dnd5e::Content::Block::Table;
	TableBlock.Payload = FInstancedStruct::Make<FDnd5eTableContent>(LargeTable);
	TestTrue(TEXT("Large table previews report their row cap"),
		Dnd5eBrowserText::FormatDescription({TableBlock}).ToString().Contains(TEXT("Table preview shortened")));
	return !HasAnyErrors();
}

#endif
