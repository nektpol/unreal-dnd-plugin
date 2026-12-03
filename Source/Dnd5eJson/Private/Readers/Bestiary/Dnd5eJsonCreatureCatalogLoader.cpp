// Developed by Neko Creative Technologies

#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLoader.h"
#include "Catalog/Dnd5eCreatureCatalog.h"
#include "Misc/Paths.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Readers/Bestiary/Dnd5eJsonLegendaryGroupReader.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureLoreReader.h"

namespace
{
	bool ReadBestiaryIndex(const FDnd5eJsonDocument& Document, TArray<FString>& Files,
		TArray<FDnd5eDiagnostic>& Diagnostics)
	{
		using namespace Dnd5eJsonReader;
		FReadState State{Document.Context, Document.JsonText, Diagnostics};
		TSharedPtr<FJsonValue> RootValue;
		TSharedPtr<FJsonObject> Index;
		if (!ValidateReadContext(State) || !ValidateDocumentText(State) || !PreflightJson(State) ||
			!ParseJsonDocument(RootValue, State) || !RequireObject(RootValue, TEXT(""), Index, State))
		{
			return false;
		}
		if (Index->Values.IsEmpty())
		{
			return Fail(State, Codes::InvalidFieldValue, TEXT(""), TEXT("Bestiary index has no files."));
		}
		if (Index->Values.Num() > 1024)
		{
			return Fail(State, Codes::ResourceLimitExceeded, TEXT(""), TEXT("Bestiary index has more than 1024 entries."));
		}

		Files.Reserve(Index->Values.Num());
		for (const auto& Pair : Index->Values)
		{
			const FString Source(Pair.Key.Len(), *Pair.Key);
			FString File;
			if (!ValidateIdentityText(Source, AppendPointer(TEXT(""), Source), State) ||
				!ReadRequiredString(*Index, *Source, TEXT(""), File, State))
			{
				return false;
			}
			Files.Add(MoveTemp(File));
		}
		Files.Sort([](const FString& Left, const FString& Right)
		{
			return Left.Compare(Right, ESearchCase::CaseSensitive) < 0;
		});
		return true;
	}

    bool ReadBestiaryLoreDocuments(const FDnd5eJsonCreatureCatalogLoadRequest& Request, const FString& Root,
        const TArray<FString>& ReservedPaths, int64& TotalBytes, TArray<FDnd5eJsonDocument>& OutDocuments,
        TArray<FDnd5eDiagnostic>& Diagnostics)
    {
        using namespace Dnd5eJsonLocalDocuments;
        if (!Request.bUseLoreIndex && Request.LoreFile.IsEmpty()) { return true; }
        if (Request.bUseLoreIndex && !Request.LoreFile.IsEmpty())
        {
            return LoadError(Diagnostics, TEXT("Dnd5e.Json.Load.ConflictingLoreSelection"),
                TEXT("Choose either Use Lore Index or a single Lore File."), Request.LoreFile);
        }

        const auto ContainsPath = [](const TArray<FString>& Paths, const FString& Path)
        {
            return Paths.ContainsByPredicate([&Path](const FString& Existing)
            {
                return FPaths::IsSamePath(Existing, Path);
            });
        };

        TArray<FString> Files;
        FString LoreIndexPath;
        if (Request.bUseLoreIndex)
        {
            const FString IndexFile = TEXT("fluff-index.json");
            if (!ResolveSelectedFile(Root, IndexFile, Request.DatasetNamespace, LoreIndexPath, Diagnostics)) { return false; }
            if (ContainsPath(ReservedPaths, LoreIndexPath))
            {
                return LoadError(Diagnostics, TEXT("Dnd5e.Json.Load.DuplicateFile"),
                    TEXT("The lore index must be separate from the primary dataset inputs."), IndexFile);
            }
            FDnd5eJsonDocument LoreIndex;
            if (!ReadDocument(LoreIndexPath, IndexFile, Request.DatasetNamespace, TotalBytes, LoreIndex, Diagnostics) ||
                !ReadBestiaryIndex(LoreIndex, Files, Diagnostics))
            {
                return false;
            }
        }
        else
        {
            Files.Add(Request.LoreFile);
        }

        TArray<FString> ReadPaths;
        for (const FString& File : Files)
        {
            FString FullPath;
            if (!ResolveSelectedFile(Root, File, Request.DatasetNamespace, FullPath, Diagnostics)) { return false; }
            if (ContainsPath(ReservedPaths, FullPath) ||
                (!LoreIndexPath.IsEmpty() && FPaths::IsSamePath(LoreIndexPath, FullPath)))
            {
                return LoadError(Diagnostics, TEXT("Dnd5e.Json.Load.DuplicateFile"),
                    TEXT("A lore document must be separate from index, template, and creature documents."), File);
            }
            if (ContainsPath(ReadPaths, FullPath)) { continue; }

            FDnd5eJsonDocument Lore;
            if (!ReadDocument(FullPath, File, Request.DatasetNamespace, TotalBytes, Lore, Diagnostics)) { return false; }
            ReadPaths.Add(MoveTemp(FullPath));
            OutDocuments.Add(MoveTemp(Lore));
        }
        return true;
    }

	bool HasBestiaryReadErrors(const FDnd5eCreatureDocumentAudit& Document)
	{
		const auto IsError = [](const FDnd5eDiagnostic& Diagnostic)
		{
			return Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error;
		};
		return Document.Status != EDnd5eJsonReadStatus::Success ||
			Document.Diagnostics.ContainsByPredicate(IsError) ||
			Document.Rows.ContainsByPredicate([&IsError](const FDnd5eCreatureAuditRow& Row)
			{
				return Row.Status != EDnd5eJsonReadStatus::Success || Row.Diagnostics.ContainsByPredicate(IsError);
			});
	}
}

FDnd5eJsonCreatureCatalogLoadResult FDnd5eJsonCreatureCatalogLoader::LoadCatalog(
	const FDnd5eJsonCreatureCatalogLoadRequest& Request, FDnd5eCreatureCatalog& Catalog)
{
	using namespace Dnd5eJsonLocalDocuments;
	FDnd5eJsonCreatureCatalogLoadResult Result;
	Result.Status = EDnd5eJsonReadStatus::Failure;

	const FString IndexFile = TEXT("index.json");
	FString Root;
	FString IndexPath;
	int64 TotalBytes = 0;
	FDnd5eJsonDocument Index;
	if (!ResolveDatasetRoot(Request.DatasetRoot, Request.DatasetNamespace, Root, Result.Diagnostics) ||
		!ResolveSelectedFile(Root, IndexFile, Request.DatasetNamespace, IndexPath, Result.Diagnostics) ||
		!ReadDocument(IndexPath, IndexFile, Request.DatasetNamespace, TotalBytes, Index, Result.Diagnostics))
	{
		return Result;
	}

	TArray<FString> Files;
	if (!ReadBestiaryIndex(Index, Files, Result.Diagnostics)) { return Result; }

	FString TemplatePath;
	const bool bHasTemplate = !Request.TemplateFile.IsEmpty();
	if (bHasTemplate)
	{
		if (!ResolveSelectedFile(Root, Request.TemplateFile, Request.DatasetNamespace, TemplatePath, Result.Diagnostics))
		{
			return Result;
		}
		if (FPaths::IsSamePath(IndexPath, TemplatePath))
		{
			LoadError(Result.Diagnostics, TEXT("Dnd5e.Json.Load.DuplicateFile"),
				TEXT("The template must be separate from the index."), Request.TemplateFile);
			return Result;
		}
	}

	TArray<FString> ReadPaths;
	TArray<FDnd5eJsonDocument> Documents;
	ReadPaths.Reserve(Files.Num());
	Documents.Reserve(Files.Num());
	for (const FString& File : Files)
	{
		FString FullPath;
		if (!ResolveSelectedFile(Root, File, Request.DatasetNamespace, FullPath, Result.Diagnostics))
		{
			return Result;
		}
		if (FPaths::IsSamePath(IndexPath, FullPath) || (bHasTemplate && FPaths::IsSamePath(TemplatePath, FullPath)))
		{
			LoadError(Result.Diagnostics, TEXT("Dnd5e.Json.Load.DuplicateFile"),
				TEXT("The index and template cannot also be creature documents."), File);
			return Result;
		}
		if (ReadPaths.ContainsByPredicate([&FullPath](const FString& Existing)
		{
			return FPaths::IsSamePath(Existing, FullPath);
		}))
		{
			continue;
		}

		FDnd5eJsonDocument Document;
		if (!ReadDocument(FullPath, File, Request.DatasetNamespace, TotalBytes, Document, Result.Diagnostics))
		{
			return Result;
		}
		ReadPaths.Add(MoveTemp(FullPath));
		Documents.Add(MoveTemp(Document));
	}

	FDnd5eJsonDocument Template;
	if (bHasTemplate &&
		!ReadDocument(TemplatePath, Request.TemplateFile, Request.DatasetNamespace, TotalBytes, Template, Result.Diagnostics))
	{
		return Result;
	}

	auto Batch = FDnd5eJsonCreatureReader::ReadDocuments(Documents, bHasTemplate ? &Template : nullptr, Request.bIncludeVersions);
	Result.Documents = MoveTemp(Batch.Documents);
	if (Result.Documents.ContainsByPredicate(HasBestiaryReadErrors))
	{
		return Result;
	}
	ReadPaths.Add(IndexPath);
	if (bHasTemplate) { ReadPaths.Add(TemplatePath); }
	const FString GroupsFile = TEXT("legendarygroups.json");
	if (FPaths::FileExists(FPaths::Combine(Root, GroupsFile)))
	{
		FString GroupsPath;
		if (!ResolveSelectedFile(Root, GroupsFile, Request.DatasetNamespace, GroupsPath, Result.Diagnostics))
		{
			return Result;
		}
		if (ReadPaths.ContainsByPredicate([&GroupsPath](const FString& Existing)
		{
			return FPaths::IsSamePath(Existing, GroupsPath);
		}))
		{
			LoadError(Result.Diagnostics, TEXT("Dnd5e.Json.Load.DuplicateFile"),
				TEXT("The legendary group file must be separate from index, template, and creature documents."), GroupsFile);
			return Result;
		}

		FDnd5eJsonDocument Groups;
		if (!ReadDocument(GroupsPath, GroupsFile, Request.DatasetNamespace, TotalBytes, Groups, Result.Diagnostics) ||
			!Dnd5eJsonLegendaryGroupReader::ReadAndAttach(Groups, Batch.Creatures, Result.Diagnostics,
				bHasTemplate ? &Template : nullptr))
		{
			return Result;
		}
		ReadPaths.Add(MoveTemp(GroupsPath));
	}

	TArray<FDnd5eJsonDocument> LoreDocuments;
	if (!ReadBestiaryLoreDocuments(Request, Root, ReadPaths, TotalBytes, LoreDocuments, Result.Diagnostics) ||
		!Dnd5eJsonCreatureLoreReader::ReadAndAttach(LoreDocuments, Batch.Creatures, Result.Diagnostics))
	{
		return Result;
	}
	TMap<FDnd5eRecordId, int32> BaseRows;
	for (int32 CreatureIndex = 0; CreatureIndex < Batch.Creatures.Num(); ++CreatureIndex)
	{
		BaseRows.Add(Batch.Creatures[CreatureIndex].Header.RecordId, CreatureIndex);
	}
	for (auto& Creature : Batch.Creatures)
	{
		if (const int32* Parent = BaseRows.Find(Creature.VersionOf))
		{
			const auto& Base = Batch.Creatures[*Parent].SupplementaryContent;
			if (Creature.SupplementaryContent.Entries.IsEmpty()) { Creature.SupplementaryContent.Entries = Base.Entries; }
			if (Creature.SupplementaryContent.Images.IsEmpty()) { Creature.SupplementaryContent.Images = Base.Images; }
		}
	}
	TArray<FDnd5eDiagnostic> CatalogDiagnostics;
	const bool bPublished = Catalog.ReplaceCreatures(MoveTemp(Batch.Creatures), CatalogDiagnostics);
	Result.Diagnostics.Append(MoveTemp(CatalogDiagnostics));
	if (!bPublished) { return Result; }

	Result.CreatureCount = Catalog.GetCreatureCount();
	Result.Status = EDnd5eJsonReadStatus::Success;
	return Result;
}