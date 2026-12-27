// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "Dnd5eTags.h"
#include "Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureReader.h"
#include "Readers/Spells/Dnd5eJsonSpellCatalogLibrary.h"

namespace
{
	const Dnd5eBestiaryStatBlockText::FSection* FindSpellcastingSection(const Dnd5eBestiaryStatBlockText::FStatBlock& Card)
	{
		return Card.Sections.FindByPredicate([](const auto& Section) { return Section.Heading.ToString() == TEXT("Spellcasting"); });
	}

	bool ContainsSpell(const UDnd5eSpellCatalogObject& Catalog, TConstArrayView<FDnd5eRecordId> Links, const TCHAR* Source, const TCHAR* Name)
	{
		for (const auto& Id : Links)
		{
			FDnd5eSpell Spell;
			if (Catalog.TryGetSpell(Id, Spell) && Spell.Header.DisplayName == Name &&
				!Spell.Header.Provenance.IsEmpty() && Spell.Header.Provenance[0].SourceId == Source) { return true; }
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiarySpellLinksTest, "Dnd5e.Bestiary.Editor.SpellcastingLinks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiarySpellLinksTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonDocument CreatureDocument;
	CreatureDocument.Context.DatasetNamespace = TEXT("spell-link-test");
	CreatureDocument.Context.RelativeFilePath = TEXT("creature.json");
	CreatureDocument.JsonText = TEXT(R"json({"monster":[{
		"name":"Invented Caster","source":"SYN","size":["M"],"type":"fey",
		"spellcasting":[{"name":"Lantern Magic","headerEntries":["Use {@spell invented gleam|XPHB|Bright <light> & shade}."],
			"will":["{@spell invented gleam}", "plain text", "{@spell invented gleam|OTHER}", {"entry":"{@spell hidden spell|PHB}","hidden":true}]}]
	}]})json");
	const auto Creature = FDnd5eJsonCreatureReader::ReadCreature(CreatureDocument, TEXT("Invented Caster"), TEXT("SYN"));
	if (!TestTrue(TEXT("Creature spellcasting parses"), Creature.Status == EDnd5eJsonReadStatus::Success)) { return false; }

	FDnd5eJsonSpellCatalogBuildRequest Request;
	auto& SpellDocument = Request.SpellDocuments.AddDefaulted_GetRef();
	SpellDocument.Context.DatasetNamespace = CreatureDocument.Context.DatasetNamespace;
	SpellDocument.Context.RelativeFilePath = TEXT("spells.json");
	const FString Row = TEXT(R"json({"name":"Invented Gleam","source":"%s","level":0,"school":"V","time":[{"number":1,"unit":"action"}],
		"range":{"type":"point","distance":{"type":"self"}},"components":{"v":true},"duration":[{"type":"instant"}],
		"entries":["An invented glimmer."]})json");
	SpellDocument.JsonText = TEXT("{\"spell\":[") + Row.Replace(TEXT("%s"), TEXT("PHB")) + TEXT(",") + Row.Replace(TEXT("%s"), TEXT("XPHB")) + TEXT("]}");
	auto* Catalog = NewObject<UDnd5eSpellCatalogObject>();
	if (!TestTrue(TEXT("Two same-name spell publications load"),
		UDnd5eJsonSpellCatalogLibrary::BuildSpellCatalog(Catalog, Request).Status == EDnd5eJsonReadStatus::Success)) { return false; }

	const auto Card = Dnd5eBestiaryStatBlockText::Build(Creature.Creature, {.Spells = Catalog});
	const auto* Section = FindSpellcastingSection(Card);
	if (!TestNotNull(TEXT("Spellcasting section"), Section)) { return false; }
	TestEqual(TEXT("Only resolved occurrences produce links"), Card.Links.Num(), 2);
	TestTrue(TEXT("Omitted 5etools source links to PHB"), ContainsSpell(*Catalog, Card.Links, TEXT("PHB"), TEXT("Invented Gleam")));
	TestTrue(TEXT("Explicit source links to XPHB"), ContainsSpell(*Catalog, Card.Links, TEXT("XPHB"), TEXT("Invented Gleam")));
	const FString Markup = Section->BodyMarkup.ToString();
	TestTrue(TEXT("Header aliases are escaped and link to the explicit publication"),
		Markup.Contains(TEXT("<a id=\"dnd5e-reference\" target=\"0\">Bright &lt;light&gt; &amp; shade</>")));
	TestTrue(TEXT("List order and punctuation retain unread or unresolved values as text"),
		Markup.Contains(TEXT("<a id=\"dnd5e-reference\" target=\"1\">invented gleam</>, plain text, invented gleam")));
	TestFalse(TEXT("Hidden spells are not displayed"), Markup.Contains(TEXT("hidden spell")));
	const auto Unloaded = Dnd5eBestiaryStatBlockText::Build(Creature.Creature);
	const auto* UnloadedSection = FindSpellcastingSection(Unloaded);
	TestTrue(TEXT("An unloaded spell catalog preserves the plain stat block"),
		UnloadedSection && Unloaded.Links.IsEmpty() && UnloadedSection->Body.EqualTo(Section->Body));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiarySpellLinksSnapshotTest, "Dnd5e.Bestiary.Editor.SpellcastingLinksLocalSnapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiarySpellLinksSnapshotTest::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eSpellLinksDataRoot="), Root)) { return true; }
	FDnd5eJsonSpellCatalogLoadRequest Request;
	Request.DatasetRoot = Root;
	Request.DatasetNamespace = TEXT("spell-link-snapshot");
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Root / TEXT("spells/spells-*.json")), true, false);
	for (const FString& File : Files) { Request.SpellFiles.Add(TEXT("spells") / File); }
	auto* Catalog = NewObject<UDnd5eSpellCatalogObject>();
	if (!TestTrue(TEXT("Local spell library loads"),
		UDnd5eJsonSpellCatalogLibrary::LoadSpellCatalog(Catalog, Request).Status == EDnd5eJsonReadStatus::Success)) { return false; }

	FDnd5eJsonRuleDefinitionLoadRequest RuleRequest;
	RuleRequest.DatasetRoot = Root;
	RuleRequest.DatasetNamespace = Request.DatasetNamespace;
	auto* Rules = NewObject<UDnd5eRuleDefinitionCatalogObject>();
	if (!TestTrue(TEXT("Local shared definitions load"),
		UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Rules, RuleRequest).Status == EDnd5eJsonReadStatus::Success)) { return false; }
	const Dnd5eBestiaryReferences::FCatalogs Catalogs{.Spells = Catalog, .Rules = Rules};

	for (const bool bRevised : {false, true})
	{
		FDnd5eJsonDocument Document;
		Document.Context.DatasetNamespace = Request.DatasetNamespace;
		Document.Context.RelativeFilePath = bRevised ? TEXT("bestiary/bestiary-xmm.json") : TEXT("bestiary/bestiary-mm.json");
		if (!TestTrue(TEXT("Read selected Bestiary file"),
			FFileHelper::LoadFileToString(Document.JsonText, *(Root / Document.Context.RelativeFilePath)))) { return false; }
		const auto Creature = FDnd5eJsonCreatureReader::ReadCreature(Document, TEXT("Lich"), bRevised ? TEXT("XMM") : TEXT("MM"));
		if (!TestTrue(TEXT("Read the requested Lich edition"), Creature.Status == EDnd5eJsonReadStatus::Success)) { return false; }
		const auto Card = Dnd5eBestiaryStatBlockText::Build(Creature.Creature, Catalogs);
		const auto* Section = FindSpellcastingSection(Card);
		TestTrue(TEXT("Lich spellcasting resolves the correct Shield publication"),
			Section && ContainsSpell(*Catalog, Card.Links, bRevised ? TEXT("XPHB") : TEXT("PHB"), TEXT("Shield")));
		const FString ExpectedSource = bRevised ? TEXT("XPHB") : TEXT("PHB");
		int32 CharmedIndex = INDEX_NONE;
		for (int32 Index = 0; Index < Card.Links.Num(); ++Index)
		{
			const auto& Id = Card.Links[Index];
			if (Id.Category != Dnd5e::Category::Condition) { continue; }
			FDnd5eRuleDefinition Rule;
			if (Rules->TryGetDefinition(Id, Rule) && Rule.Header.DisplayName == TEXT("Charmed") &&
				!Rule.Header.Provenance.IsEmpty() && Rule.Header.Provenance[0].SourceId == ExpectedSource)
			{
				CharmedIndex = Index;
				break;
			}
		}
		if (TestTrue(TEXT("Lich condition immunity resolves the publication-specific Charmed definition"), CharmedIndex != INDEX_NONE))
		{
			TestTrue(TEXT("Charmed has an interactive stat-block run"), Card.FactsMarkup.ToString().Contains(
				FString::Printf(TEXT("<a id=\"dnd5e-reference\" target=\"%d\">charmed</>"), CharmedIndex)));
			Dnd5eBestiaryReferences::FPreview Preview;
			TestTrue(TEXT("The same Charmed record provides a nonempty hover and click preview"),
				Dnd5eBestiaryReferences::ReadPreview(Catalogs, Card.Links[CharmedIndex], Preview) &&
				Preview.Title.ToString() == TEXT("Charmed") && Preview.Source.ToString().Contains(ExpectedSource) && !Preview.Body.IsEmpty());
		}
	}
	return !HasAnyErrors();
}
#endif
