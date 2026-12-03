// Developed by Neko Creative Technologies

#if WITH_DEV_AUTOMATION_TESTS
#include "Catalog/Dnd5eCreatureCatalog.h"
#include "UObject/UnrealType.h"
#include "Content/Dnd5eContentType.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLoader.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureReader.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	struct FBestiaryAuditSample
	{
		int32 Count = 0;
		FString File;
		FString Pointer;
	};

	bool ReadIndex(const FString& Root, TArray<FString>& OutFiles)
	{
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *FPaths::Combine(Root, TEXT("index.json")))) { return false; }

		TSharedPtr<FJsonObject> Index;
		const auto Reader = TJsonReaderFactory<>::Create(Json);
		if (!FJsonSerializer::Deserialize(Reader, Index) || !Index.IsValid()) { return false; }

		TSet<FString> Files;
		for (const auto& Pair : Index->Values)
		{
			FString File;
			if (!Pair.Value.IsValid() || Pair.Value->Type != EJson::String || !Pair.Value->TryGetString(File) ||
				File != FPaths::GetCleanFilename(File) || File.Contains(TEXT("/")) ||
				File.Contains(TEXT("\\")) || File.Contains(TEXT(":")) ||
				!File.EndsWith(TEXT(".json"), ESearchCase::IgnoreCase))
			{
				return false;
			}
			Files.Add(MoveTemp(File));
		}
		OutFiles = Files.Array();
		OutFiles.Sort();
		return !OutFiles.IsEmpty();
	}

	FString NormalizeAuditPointer(const FString& Pointer)
	{
		TArray<FString> Parts;
		Pointer.ParseIntoArray(Parts, TEXT("/"), false);
		for (FString& Part : Parts)
		{
			if (!Part.IsEmpty() && Part.IsNumeric()) { Part = TEXT("*"); }
		}
		return FString::Join(Parts, TEXT("/"));
	}

	void AddSample(TMap<FString, FBestiaryAuditSample>& Groups, const FString& Key,
		const FString& File, const FString& Pointer)
	{
		auto& Sample = Groups.FindOrAdd(Key);
		if (Sample.Count == 0)
		{
			Sample.File = File;
			Sample.Pointer = Pointer;
		}
		++Sample.Count;
	}

	void AppendGroups(const TCHAR* Heading, const TMap<FString, FBestiaryAuditSample>& Groups, FString& Report)
	{
		Report += FString::Printf(TEXT("\n%s\nCount\tGroup\tFile\tPointer\n"), Heading);
		TArray<FString> Keys;
		Groups.GetKeys(Keys);
		Keys.Sort([&Groups](const FString& A, const FString& B)
		{
			const int32 CountA = Groups.FindChecked(A).Count;
			const int32 CountB = Groups.FindChecked(B).Count;
			return CountA == CountB ? A < B : CountA > CountB;
		});
		for (const FString& Key : Keys)
		{
			const auto& Sample = Groups.FindChecked(Key);
			Report += FString::Printf(TEXT("%d\t%s\t%s\t%s\n"),
				Sample.Count, *Key, *Sample.File, *Sample.Pointer);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryImportAudit, "Dnd5e.Bestiary.Local.SnapshotAudit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryImportAudit::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eBestiaryRoot="), Root))
	{
		AddInfo(TEXT("Supply -Dnd5eBestiaryRoot to run the local Bestiary snapshot audit."));
		return true;
	}

	TArray<FString> Files;
	if (!TestTrue(TEXT("Readable Bestiary index"), ReadIndex(Root, Files))) { return false; }

	int32 FilesOpened = 0;
	int32 BadDocuments = 0;
	int32 RowsVisited = 0;
	int32 Converted = 0;
	int32 ConvertedWithWarnings = 0;
	int32 Failed = 0;
	int32 Copies = 0;
	int32 ConvertedCopies = 0;
	int32 DeferredCopies = 0;
	TArray<FString> Unreadable;
	TMap<FString, FBestiaryAuditSample> Shapes;
	TMap<FString, FBestiaryAuditSample> CopyShapes;
	TMap<FString, FBestiaryAuditSample> Diagnostics;

	TArray<FDnd5eJsonDocument> Documents;
	for (const FString& File : Files)
	{
		FDnd5eJsonDocument Document;
		Document.Context.DatasetNamespace = TEXT("local-bestiary-audit");
		Document.Context.RelativeFilePath = File;
		if (!FFileHelper::LoadFileToString(Document.JsonText, *FPaths::Combine(Root, File)))
		{
			Unreadable.Add(File);
			continue;
		}
		++FilesOpened;

		Documents.Add(MoveTemp(Document));
	}

	FDnd5eJsonDocument TemplateDocument;
	TemplateDocument.Context.DatasetNamespace = TEXT("local-bestiary-audit");
	TemplateDocument.Context.RelativeFilePath = TEXT("template.json");
	const bool bLoadedTemplates = FFileHelper::LoadFileToString(
		TemplateDocument.JsonText, *FPaths::Combine(Root, TEXT("template.json")));
	const auto Audits = bLoadedTemplates
		? FDnd5eJsonCreatureReader::AuditDocuments(Documents, TemplateDocument)
		: FDnd5eJsonCreatureReader::AuditDocuments(Documents);
	for (int32 Index = 0; Index < Audits.Num(); ++Index)
	{
		const FString& File = Documents[Index].Context.RelativeFilePath;
		const auto& Audit = Audits[Index];
		if (Audit.Status != EDnd5eJsonReadStatus::Success) { ++BadDocuments; }
		for (const auto& Diagnostic : Audit.Diagnostics)
		{
			const FString Key = Diagnostic.Code.ToString() + TEXT(" ") + NormalizeAuditPointer(Diagnostic.JsonPointer);
			AddSample(Diagnostics, Key, Diagnostic.RelativeFilePath.IsEmpty() ? File : Diagnostic.RelativeFilePath, Diagnostic.JsonPointer);
		}

		for (const auto& Row : Audit.Rows)
		{
			++RowsVisited;
			if (Row.bIsCopy) { ++Copies; }
			if (Row.Status == EDnd5eJsonReadStatus::Success)
			{
				++Converted;
				if (Row.bIsCopy) { ++ConvertedCopies; }
				if (Row.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
				{
					return Diagnostic.Severity == EDnd5eDiagnosticSeverity::Warning;
				}))
				{
					++ConvertedWithWarnings;
				}
			}
			else
			{
				++Failed;
				if (Row.bIsCopy && Row.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
				{
					return Diagnostic.Code == FName(TEXT("Dnd5e.Json.UnsupportedRequiredValue")) &&
						(Diagnostic.JsonPointer.EndsWith(TEXT("/_copy/_mod")) ||
						Diagnostic.JsonPointer.EndsWith(TEXT("/_copy/_templates")) ||
						Diagnostic.JsonPointer.EndsWith(TEXT("/apply/_mod")));
				}))
				{
					++DeferredCopies;
				}
			}

			auto& ShapeGroups = Row.bIsCopy ? CopyShapes : Shapes;
			for (const auto& Shape : Row.FieldShapes)
			{
				AddSample(ShapeGroups, Shape.Path + TEXT(" / ") + Shape.JsonType, File, Shape.JsonPointer);
			}
			for (const auto& Diagnostic : Row.Diagnostics)
			{
				const FString Key = Diagnostic.Code.ToString() + TEXT(" ") + NormalizeAuditPointer(Diagnostic.JsonPointer);
				AddSample(Diagnostics, Key, Diagnostic.RelativeFilePath.IsEmpty() ? File : Diagnostic.RelativeFilePath, Diagnostic.JsonPointer);
			}
		}
	}

	FString Report = FString::Printf(
		TEXT("Indexed files: %d\nFiles opened: %d\nInvalid envelopes: %d\nRows visited: %d\n")
		TEXT("Converted: %d\nConverted with warnings: %d\nFailed conversion: %d\nCopy rows: %d\n"),
		Files.Num(), FilesOpened, BadDocuments, RowsVisited, Converted, ConvertedWithWarnings, Failed, Copies);
	Report += FString::Printf(TEXT("Converted direct rows: %d\nConverted copies: %d\nDeferred copies: %d\nOther copy failures: %d\n"),
		Converted - ConvertedCopies, ConvertedCopies, DeferredCopies, Copies - ConvertedCopies - DeferredCopies);
	for (const FString& File : Unreadable) { Report += TEXT("Unreadable file: ") + File + TEXT("\n"); }
	AppendGroups(TEXT("Direct row field shapes"), Shapes, Report);
	AppendGroups(TEXT("Copy row field shapes"), CopyShapes, Report);
	AppendGroups(TEXT("Reader diagnostics"), Diagnostics, Report);

	const FString ReportDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/BestiaryAudit"));
	IFileManager::Get().MakeDirectory(*ReportDir, true);
	const FString ReportPath = FPaths::Combine(ReportDir, TEXT("summary.tsv"));
	TestTrue(TEXT("Audit report saved"), FFileHelper::SaveStringToFile(Report, *ReportPath));
	AddInfo(TEXT("Bestiary audit report: ") + ReportPath);
	TestEqual(TEXT("All indexed files opened"), FilesOpened, Files.Num());
	TestEqual(TEXT("All file envelopes traversed"), BadDocuments, 0);
	TestEqual(TEXT("Every visited row has a conversion outcome"), Converted + Failed, RowsVisited);
	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = FPaths::ConvertRelativePathToFull(Root);
	Request.DatasetNamespace = TEXT("local-bestiary-audit");
	Request.bIncludeVersions = false;
	if (bLoadedTemplates) { Request.TemplateFile = TEXT("template.json"); }
	FParse::Value(FCommandLine::Get(), TEXT("Dnd5eBestiaryLoreFile="), Request.LoreFile);
	Request.bUseLoreIndex = FParse::Param(FCommandLine::Get(), TEXT("Dnd5eBestiaryLoreIndex"));
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (TestTrue(TEXT("Indexed loader publishes the snapshot catalog"), Loaded.Status == EDnd5eJsonReadStatus::Success))
	{
		TestEqual(TEXT("Catalog exposes every converted row"), Catalog.GetCreatureCount(), Converted);
		if (Request.bUseLoreIndex)
		{
			FDnd5eCreatureQuery Query;
			Query.Name = TEXT("Violet Fungus");
			Query.SourceId = TEXT("DoSI");
			const auto Ids = Catalog.QueryCreatureIds(Query);
			FDnd5eCreature Creature;
			TestTrue(TEXT("Violet Fungus inherits lore authored in the Monster Manual file"),
				Ids.Num() == 1 && Catalog.TryGetCreature(Ids[0], Creature) &&
				Creature.SupplementaryContent.Entries.ContainsByPredicate([](const FDnd5eContentBlock& Entry)
				{
					return Entry.Metadata.RelativeFilePath == TEXT("fluff-bestiary-mm.json");
				}));
			Query.Name = TEXT("Allosaurus");
			Query.SourceId = TEXT("XMM");
			const auto AllosaurusIds = Catalog.QueryCreatureIds(Query);
			FDnd5eCreature Allosaurus;
			TestTrue(TEXT("Allosaurus keeps its prepended image reference"),
				AllosaurusIds.Num() == 1 && Catalog.TryGetCreature(AllosaurusIds[0], Allosaurus) &&
				!Allosaurus.SupplementaryContent.Images.IsEmpty() &&
				Allosaurus.SupplementaryContent.Images[0].Metadata.JsonPointer.Contains(TEXT("/_copy/_mod/images/items")));
		}
		if (Request.LoreFile == TEXT("fluff-bestiary-mm.json"))
		{
			FDnd5eCreatureQuery Query;
			Query.Name = TEXT("Allosaurus");
			Query.SourceId = TEXT("MM");
			const auto Ids = Catalog.QueryCreatureIds(Query);
			FDnd5eCreature Allosaurus;
			if (TestTrue(TEXT("Find the Monster Manual Allosaurus"), Ids.Num() == 1 && Catalog.TryGetCreature(Ids[0], Allosaurus)))
			{
				const auto& Entries = Allosaurus.SupplementaryContent.Entries;
				TestTrue(TEXT("Allosaurus modifier precedes inherited Dinosaurs entries"), Entries.Num() >= 2 &&
					Entries[0].Metadata.JsonPointer.Contains(TEXT("/_copy/_mod/entries/items")) &&
					Entries[1].Metadata.JsonPointer.Contains(TEXT("/entries/")) &&
					!Entries[1].Metadata.JsonPointer.Contains(TEXT("/_copy/")));
			}
		}
	}
	else
	{
		for (const auto& Diagnostic : Loaded.Diagnostics)
		{
			if (Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error)
			{
				AddError(Diagnostic.Message + TEXT(" ") + Diagnostic.RelativeFilePath + Diagnostic.JsonPointer);
			}
		}
	}
	return !HasAnyErrors();
}

namespace
{
	struct FFallbackSample
	{
		int32 Count = 0;
		FString Example;
	};

	void AuditContentStruct(const UScriptStruct* Type, const void* Data,
		TMap<FString, FFallbackSample>& Samples, int32& Remaining, int32 Depth = 0)
	{
		if (!Type || !Data) { return; }
		if (Depth > 256 || --Remaining < 0) { Remaining = -1; return; }
		if (Type == FDnd5eUnsupportedContent::StaticStruct())
		{
			const auto& Unsupported = *static_cast<const FDnd5eUnsupportedContent*>(Data);
			FString Kind = TEXT("malformed text");
			if (Unsupported.SourceFragment.StartsWith(TEXT("{@")))
			{
				int32 End = 2;
				while (End < Unsupported.SourceFragment.Len() && !FChar::IsWhitespace(Unsupported.SourceFragment[End]) &&
					Unsupported.SourceFragment[End] != TEXT('}')) { ++End; }
				Kind = TEXT("inline ") + Unsupported.SourceFragment.Mid(2, End - 2);
			}
			else
			{
				TSharedPtr<FJsonObject> Object;
				const auto Reader = TJsonReaderFactory<>::Create(Unsupported.SourceFragment);
				if (FJsonSerializer::Deserialize(Reader, Object) && Object)
				{
					FString Name;
					if (Object->TryGetStringField(TEXT("type"), Name)) { Kind = TEXT("block ") + Name; }
				}
			}
			auto& Sample = Samples.FindOrAdd(Kind);
			++Sample.Count;
			if (Sample.Example.IsEmpty())
			{
				Sample.Example = Unsupported.SourceFragment.Left(2000).Replace(TEXT("\t"), TEXT(" ")).Replace(TEXT("\r"), TEXT(" ")).Replace(TEXT("\n"), TEXT(" "));
			}
			return;
		}
		if (Type == FInstancedStruct::StaticStruct())
		{
			const auto& Value = *static_cast<const FInstancedStruct*>(Data);
			if (Value.IsValid()) { AuditContentStruct(Value.GetScriptStruct(), Value.GetMemory(), Samples, Remaining, Depth + 1); }
			return;
		}
		for (TFieldIterator<FProperty> It(Type); It; ++It)
		{
			if (const auto* Struct = CastField<FStructProperty>(*It))
			{
				AuditContentStruct(Struct->Struct, Struct->ContainerPtrToValuePtr<void>(Data), Samples, Remaining, Depth + 1);
			}
			else if (const auto* Array = CastField<FArrayProperty>(*It))
			{
				const auto* Inner = CastField<FStructProperty>(Array->Inner);
				if (!Inner) { continue; }
				FScriptArrayHelper Values(Array, Array->ContainerPtrToValuePtr<void>(Data));
				for (int32 Index = 0; Index < Values.Num() && Remaining > 0; ++Index)
				{
					AuditContentStruct(Inner->Struct, Values.GetRawPtr(Index), Samples, Remaining, Depth + 1);
				}
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryContentAudit, "Dnd5e.Bestiary.Local.ContentFallbackAudit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryContentAudit::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eBestiaryRoot="), Root)) { return true; }
	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Root;
	Request.DatasetNamespace = TEXT("content-audit");
	Request.TemplateFile = TEXT("template.json");
	Request.bUseLoreIndex = true;
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Content audit publishes the full dataset with versions and lore"), Loaded.Status == EDnd5eJsonReadStatus::Success)) { return false; }
	TMap<FString, FFallbackSample> Samples;
	int32 Count = 0;
	for (const auto& Id : Catalog.QueryCreatureIds({}))
	{
		FDnd5eCreature Creature;
		if (!Catalog.TryGetCreature(Id, Creature)) { AddError(TEXT("Published creature is unavailable.")); continue; }
		int32 Remaining = 100000;
		AuditContentStruct(FDnd5eCreature::StaticStruct(), &Creature, Samples, Remaining);
		if (Remaining <= 0) { AddError(TEXT("Content inventory exceeded its per-record traversal budget.")); }
		++Count;
	}
	FString Report = TEXT("Count\tKind\tExample\n");
	TArray<FString> Keys;
	Samples.GetKeys(Keys);
	Keys.Sort([&Samples](const auto& Left, const auto& Right)
	{
		const int32 LeftCount = Samples[Left].Count;
		const int32 RightCount = Samples[Right].Count;
		return LeftCount == RightCount ? Left < Right : LeftCount > RightCount;
	});
	int32 Fallbacks = 0;
	for (const auto& Key : Keys)
	{
		const auto& Sample = Samples[Key];
		Fallbacks += Sample.Count;
		Report += FString::Printf(TEXT("%d\t%s\t%s\n"), Sample.Count, *Key, *Sample.Example);
	}
	const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/BestiaryAudit"));
	IFileManager::Get().MakeDirectory(*Directory, true);
	TestTrue(TEXT("Content inventory is saved"), FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Directory, TEXT("content-fallbacks.tsv"))));
	AddInfo(FString::Printf(TEXT("Content inventory: %d creatures, %d preserved fragments, %d distinct forms."), Count, Fallbacks, Samples.Num()));
	return !HasAnyErrors();
}

#endif