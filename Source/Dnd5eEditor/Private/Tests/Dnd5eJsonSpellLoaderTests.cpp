#if WITH_DEV_AUTOMATION_TESTS

#include "Dnd5eTestSupport.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Settings/Dnd5eEditorBestiaryDatasetSettings.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Catalog/Dnd5eCreatureCatalog.h"
#include "Catalog/Dnd5eCreatureCatalogObject.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLibrary.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLoader.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "Readers/Items/Dnd5eJsonItemCatalogLoader.h"
#include "Readers/Spells/Dnd5eJsonSpellCatalogLibrary.h"
#include "HAL/FileManager.h"
#include "Dom/JsonObject.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"

using namespace Dnd5eTests;

namespace
{
	FString LoaderSpell(const TCHAR* Name = TEXT("Invented Lantern"))
	{
		return FString::Printf(TEXT(R"json({"spell":[{
			"name":"%s","source":"SYN","level":0,"school":"V",
			"time":[{"number":1,"unit":"action"}],"range":{"type":"point","distance":{"type":"self"}},
			"components":{"v":true},"duration":[{"type":"instant"}],"entries":["An invented light uses {@dice 1d4}."]
		}]})json"), Name);
	}

	struct FLoaderFiles
	{
		FString Base = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation/Dnd5eLoaderFixtures")));
		FString Root = FPaths::Combine(Base, FGuid::NewGuid().ToString(EGuidFormats::Digits));

		~FLoaderFiles()
		{
			// Remove only this generated fixture directory, never the shared parent or a caller's dataset.
			FString Resolved = FPaths::ConvertRelativePathToFull(Root);
			if (FPaths::CollapseRelativeDirectories(Resolved) && FPaths::IsUnderDirectory(Resolved, Base) && !FPaths::IsSamePath(Resolved, Base))
			{
				IFileManager::Get().DeleteDirectory(*Resolved, false, true);
			}
		}

		bool Write(const FString& Relative, const FString& Text, FFileHelper::EEncodingOptions Encoding = FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) const
		{
			const FString Path = FPaths::Combine(Root, Relative);
			if (!FPaths::IsUnderDirectory(Path, Root) || !IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)) { return false; }
			return FFileHelper::SaveStringToFile(Text, *Path, Encoding);
		}

		bool SizedFile(const FString& Relative, int64 Size) const
		{
			const FString Path = FPaths::Combine(Root, Relative);
			if (!FPaths::IsUnderDirectory(Path, Root) || !IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)) { return false; }
			TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*Path));
			if (!Writer || Size <= 0) { return false; }
			Writer->Seek(Size - 1);
			uint8 Byte = ' ';
			Writer->Serialize(&Byte, 1);
			return !Writer->IsError();
		}

		FDnd5eJsonSpellCatalogLoadRequest Request() const
		{
			FDnd5eJsonSpellCatalogLoadRequest Result;
			Result.DatasetRoot = Root;
			Result.DatasetNamespace = TEXT("loader-synthetic");
			Result.SpellFiles = {TEXT("spells/first.json")};
			return Result;
		}
	};

	bool HasLoadError(FAutomationTestBase& Test, const FDnd5eJsonSpellCatalogBuildResult& Result, const TCHAR* Code, const TCHAR* Label = nullptr)
	{
		Test.TestTrue(TEXT("Failed load returns failure and no installed count"), Result.Status == EDnd5eJsonReadStatus::Failure && Result.SpellCount == 0);
		const auto* Error = Result.Diagnostics.FindByPredicate([&](const auto& Diagnostic) { return Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error && Diagnostic.Code == FName(Code); });
		if (!Test.TestNotNull(Code, Error)) { return false; }
		if (Label) { Test.TestEqual(TEXT("Failure retains its relative source label"), Error->RelativeFilePath, FString(Label)); }
		return true;
	}

	struct FSelectionCase
	{
		const TCHAR* Name;
		const TCHAR* Code;
		TFunction<void(FDnd5eJsonSpellCatalogLoadRequest&)> Change;
	};

	const TArray<FSelectionCase>& SelectionCases()
	{
		static const TArray<FSelectionCase> Cases = {
			{TEXT("NoFiles"), TEXT("Dnd5e.Json.Load.InvalidRequest"), [](auto& R) { R.SpellFiles.Reset(); }},
			{TEXT("MissingNamespace"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.DatasetNamespace.Reset(); }},
			{TEXT("WhitespaceNamespace"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.DatasetNamespace = TEXT(" invalid "); }},
			{TEXT("MissingRoot"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot.Reset(); }},
			{TEXT("RelativeRoot"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot = TEXT("relative-dataset"); }},
			{TEXT("DriveRelativeRoot"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot = TEXT("C:relative-dataset"); }},
			{TEXT("NonexistentRoot"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot += TEXT("/not-created"); }},
			{TEXT("RootWhitespace"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot = TEXT(" ") + R.DatasetRoot; }},
			{TEXT("RootControl"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot += TEXT("\n"); }},
			{TEXT("RootWildcard"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot += TEXT("*"); }},
			{TEXT("RootUrl"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot = TEXT("https://invalid.example/dataset"); }},
			{TEXT("EmptyFilename"), TEXT("Dnd5e.Json.Load.InvalidFilePath"), [](auto& R) { R.SpellFiles = {TEXT("")}; }},
			{TEXT("AbsoluteFilename"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.SpellFiles = {FPaths::Combine(R.DatasetRoot, TEXT("spells/first.json"))}; }},
			{TEXT("BackslashFilename"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.SpellFiles = {TEXT("spells\\first.json")}; }},
			{TEXT("ParentTraversal"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.SpellFiles = {TEXT("../first.json")}; }},
			{TEXT("EmptySegment"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.SpellFiles = {TEXT("spells//first.json")}; }},
			{TEXT("DotSegment"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.SpellFiles = {TEXT("spells/./first.json")}; }},
			{TEXT("WildcardFilename"), TEXT("Dnd5e.Json.Load.InvalidFilePath"), [](auto& R) { R.SpellFiles = {TEXT("spells/*.json")}; }},
			{TEXT("WrongExtension"), TEXT("Dnd5e.Json.Load.InvalidFilePath"), [](auto& R) { R.SpellFiles = {TEXT("spells/first.txt")}; }},
			{TEXT("DuplicateSpellFile"), TEXT("Dnd5e.Json.Load.DuplicateFile"), [](auto& R) { R.SpellFiles.Add(FString(R.SpellFiles[0])); }},
			{TEXT("MissingLookupFilename"), TEXT("Dnd5e.Json.Load.InvalidFilePath"), [](auto& R) { R.bHasAvailabilityLookup = true; }},
			{TEXT("DuplicateLookupFile"), TEXT("Dnd5e.Json.Load.DuplicateFile"), [](auto& R) { R.bHasAvailabilityLookup = true; R.AvailabilityFile = R.SpellFiles[0]; }},
			{TEXT("LookupTraversal"), TEXT("Dnd5e.Json.InvalidContext"), [](auto& R) { R.bHasAvailabilityLookup = true; R.AvailabilityFile = TEXT("../lookup.json"); }},
			{TEXT("DocumentLimit"), TEXT("Dnd5e.Json.ResourceLimitExceeded"), [](auto& R) { R.SpellFiles.SetNum(1025); }},
#if PLATFORM_WINDOWS
			{TEXT("CurrentDriveRoot"), TEXT("Dnd5e.Json.Load.InvalidDatasetRoot"), [](auto& R) { R.DatasetRoot = TEXT("/current-drive-relative"); }},
			{TEXT("CaseAliasDuplicate"), TEXT("Dnd5e.Json.Load.DuplicateFile"), [](auto& R) { R.SpellFiles.Add(TEXT("SPELLS/FIRST.JSON")); }},
#endif
		};
		return Cases;
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eLoaderSelectionTest, "Dnd5e.Json.Loader.Selection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FDnd5eLoaderSelectionTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const auto& Case : SelectionCases()) { Names.Add(Case.Name); Commands.Add(Case.Name); }
}
bool FDnd5eLoaderSelectionTest::RunTest(const FString& Parameters)
{
	const auto* Case = SelectionCases().FindByPredicate([&](const auto& Value) { return Parameters == Value.Name; });
	if (!TestNotNull(TEXT("Selection scenario exists"), Case)) { return false; }
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Create synthetic file"), Files.Write(TEXT("spells/first.json"), LoaderSpell()))) { return false; }
	FDnd5eSpellCatalog Catalog;
	const auto Valid = Files.Request();
	if (!TestTrue(TEXT("Seed active catalog"), FDnd5eJsonSpellCatalogLoader::LoadCatalog(Valid, Catalog).Status == EDnd5eJsonReadStatus::Success)) { return false; }
	const auto Before = Catalog.GetSpellIds();
	auto Request = Valid;
	Case->Change(Request);
	const auto InputBefore = Request;
	const auto Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	HasLoadError(*this, Result, Case->Code);
	TestTrue(TEXT("Invalid selection preserves active IDs"), Catalog.GetSpellIds() == Before);
	TestTrue(TEXT("Validation does not rewrite the request"), Equal(FDnd5eJsonSpellCatalogLoadRequest::StaticStruct(), &Request, &InputBefore));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLoaderReadTest, "Dnd5e.Json.Loader.ReadBuildAndProvenance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eLoaderReadTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Write ordered synthetic records"), Files.Write(TEXT("spells/first.json"), LoaderSpell(TEXT("Invented Lantern Ω"))) && Files.Write(TEXT("spells/second.JSON"), LoaderSpell(TEXT("Invented Chime"))))) { return false; }
	auto Request = Files.Request();
	Request.SpellFiles.Add(TEXT("spells/second.JSON"));
	Request.AvailabilityFile = TEXT("../inactive-invalid-value.json");
	const auto Before = Request;
	FDnd5eSpellCatalog Catalog;
	const auto Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Load all selected documents and ignore inactive lookup"), Result.Status == EDnd5eJsonReadStatus::Success && Result.SpellCount == 2 && Result.Diagnostics.IsEmpty())) { return false; }
	TestTrue(TEXT("Load preserves original path selection"), Equal(FDnd5eJsonSpellCatalogLoadRequest::StaticStruct(), &Request, &Before));
	const auto Ids = Catalog.GetSpellIds();
	if (!TestEqual(TEXT("Two installed records"), Ids.Num(), 2)) { return false; }
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		FDnd5eSpell Spell;
		if (!TestTrue(TEXT("Returned ID resolves"), Catalog.TryGetSpell(Ids[Index], Spell))) { return false; }
		TestEqual(TEXT("Dataset namespace is caller-supplied"), Ids[Index].DatasetNamespace, Request.DatasetNamespace);
		TestFalse(TEXT("Absolute root is not identity"), Ids[Index].SourceKey.Contains(Request.DatasetRoot));
		if (!TestEqual(TEXT("One primary provenance entry"), Spell.Header.Provenance.Num(), 1)) { return false; }
		TestEqual(TEXT("Original relative filename and order"), Spell.Header.Provenance[0].RelativeFilePath, Request.SpellFiles[Index]);
		TestEqual(TEXT("Each file has its own record index"), Spell.Header.Provenance[0].JsonPointer, FString(TEXT("/spell/0")));
		TestEqual(TEXT("Publication is retained separately from the root"), Spell.Header.Provenance[0].SourceId, FString(TEXT("SYN")));
		TestFalse(TEXT("No lookup leaves availability unknown"), Spell.bHasAvailabilityData);
		TestEqual(TEXT("File order and Unicode name survive"), Spell.Header.DisplayName, FString(Index == 0 ? TEXT("Invented Lantern Ω") : TEXT("Invented Chime")));
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLoaderAtomicTest, "Dnd5e.Json.Loader.AtomicFailureAndClear", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eLoaderAtomicTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Write seed record"), Files.Write(TEXT("spells/first.json"), LoaderSpell()))) { return false; }
	const auto Valid = Files.Request();
	FDnd5eSpellCatalog Catalog;
	if (!TestTrue(TEXT("Seed catalog"), FDnd5eJsonSpellCatalogLoader::LoadCatalog(Valid, Catalog).Status == EDnd5eJsonReadStatus::Success)) { return false; }
	const auto Before = Catalog.GetSpellIds();
	auto Request = Valid; Request.SpellFiles.Add(TEXT("spells/missing.json"));
	auto Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	if (HasLoadError(*this, Result, TEXT("Dnd5e.Json.Load.FileReadFailed"), TEXT("spells/missing.json"))) { TestTrue(TEXT("Read failure has no JSON pointer"), Result.Diagnostics.Last().JsonPointer.IsEmpty()); }
	TestTrue(TEXT("A missing later file cannot partially replace"), Catalog.GetSpellIds() == Before);
	Request.SpellFiles = {TEXT("spells/missing.json"), TEXT("../escape.json")};
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	HasLoadError(*this, Result, TEXT("Dnd5e.Json.InvalidContext"), TEXT("../escape.json"));
	TestTrue(TEXT("All selection validation precedes reads"), !Result.Diagnostics.ContainsByPredicate([](const auto& Value) { return Value.Code == FName(TEXT("Dnd5e.Json.Load.FileReadFailed")); }));
	if (!TestTrue(TEXT("Write malformed and duplicate documents"), Files.Write(TEXT("spells/bad.json"), TEXT("{")) && Files.Write(TEXT("spells/duplicate.json"), LoaderSpell()) && Files.Write(TEXT("spells/empty.json"), TEXT("")))) { return false; }
	Request = Valid; Request.SpellFiles.Add(TEXT("spells/bad.json"));
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	HasLoadError(*this, Result, TEXT("Dnd5e.Json.InvalidSyntax"), TEXT("spells/bad.json"));
	TestTrue(TEXT("Later parsing failure preserves old IDs"), Catalog.GetSpellIds() == Before);
	Request = Valid; Request.SpellFiles.Add(TEXT("spells/duplicate.json"));
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	HasLoadError(*this, Result, TEXT("Dnd5e.Catalog.DuplicateRecordId"));
	TestTrue(TEXT("Unique files with duplicate record IDs fail atomically"), Catalog.GetSpellIds() == Before);
	Request = Valid; Request.SpellFiles = {TEXT("spells/empty.json")};
	HasLoadError(*this, FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog), TEXT("Dnd5e.Json.EmptyInput"), TEXT("spells/empty.json"));
	TestTrue(TEXT("Empty text is not an implicit clear"), Catalog.GetSpellIds() == Before);
	if (!TestTrue(TEXT("Create a directory whose name ends in json"), IFileManager::Get().MakeDirectory(*FPaths::Combine(Files.Root, TEXT("spells/folder.json")), true))) { return false; }
	Request.SpellFiles = {TEXT("spells/folder.json")};
	HasLoadError(*this, FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog), TEXT("Dnd5e.Json.Load.FileReadFailed"), TEXT("spells/folder.json"));
	if (!TestTrue(TEXT("Write an explicit empty spell array"), Files.Write(TEXT("spells/clear.json"), TEXT("{\"spell\":[]}")))) { return false; }
	Request.SpellFiles = {TEXT("spells/clear.json")};
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Explicit empty document clears after a successful load"), Result.Status == EDnd5eJsonReadStatus::Success && Result.SpellCount == 0 && Catalog.GetSpellCount() == 0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLoaderAvailabilityTest, "Dnd5e.Json.Loader.AvailabilityAndWarnings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eLoaderAvailabilityTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	const FString Lookup = TEXT("{\"syn\":{\"invented lantern\":{\"class\":{\"SYN\":{\"Lantern Adept\":true}}}}}");
	if (!TestTrue(TEXT("Write spell and lookup"), Files.Write(TEXT("spells/first.json"), LoaderSpell()) && Files.Write(TEXT("generated/lookup.json"), Lookup))) { return false; }
	auto Request = Files.Request(); Request.bHasAvailabilityLookup = true; Request.AvailabilityFile = TEXT("generated/lookup.json");
	FDnd5eSpellCatalog Catalog;
	const auto Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Selected lookup joins through the builder"), Result.Status == EDnd5eJsonReadStatus::Success && Result.SpellCount == 1)) { return false; }
	FDnd5eSpell Spell;
	if (!TestTrue(TEXT("Retrieve joined record"), Catalog.TryGetSpell(Catalog.GetSpellIds()[0], Spell) && Spell.Availability.Num() == 1)) { return false; }
	TestTrue(TEXT("Lookup presence and relative origin survive"), Spell.bHasAvailabilityData && Spell.Availability[0].Provider.Name == TEXT("Lantern Adept") && Spell.Availability[0].Provenance.RelativeFilePath == Request.AvailabilityFile);
	const auto Before = Catalog.GetSpellIds();
	Request.AvailabilityFile = TEXT("generated/missing.json");
	HasLoadError(*this, FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog), TEXT("Dnd5e.Json.Load.FileReadFailed"), TEXT("generated/missing.json"));
	TestTrue(TEXT("Missing lookup preserves installed data"), Catalog.GetSpellIds() == Before);
	if (!TestTrue(TEXT("Write malformed lookup"), Files.Write(TEXT("generated/bad.json"), TEXT("[]")))) { return false; }
	Request.AvailabilityFile = TEXT("generated/bad.json");
	HasLoadError(*this, FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog), TEXT("Dnd5e.Json.InvalidFieldValue"), TEXT("generated/bad.json"));
	TestTrue(TEXT("Malformed lookup preserves installed data"), Catalog.GetSpellIds() == Before);
	const FString Unsupported = LoaderSpell().Replace(TEXT("An invented light uses {@dice 1d4}."), TEXT("An invented {@futureRule value}."));
	if (!TestTrue(TEXT("Write a future annotation and empty lookup"), Files.Write(TEXT("spells/first.json"), Unsupported) && Files.Write(TEXT("generated/empty.json"), TEXT("{}")))) { return false; }
	Request.AvailabilityFile = TEXT("generated/empty.json");
	const auto Warned = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Preservation warning passes through"), Warned.Status == EDnd5eJsonReadStatus::Success && Warned.Diagnostics.ContainsByPredicate([](const auto& Value) { return Value.Code == FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent")) && Value.Severity == EDnd5eDiagnosticSeverity::Warning; }));
	TestTrue(TEXT("Missing lookup entry stays informational"), Warned.Diagnostics.ContainsByPredicate([](const auto& Value) { return Value.Code == FName(TEXT("Dnd5e.Json.AvailabilityEntryNotFound")) && Value.Severity == EDnd5eDiagnosticSeverity::Info; }));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLoaderEncodingLimitsTest, "Dnd5e.Json.Loader.EncodingAndByteLimits", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eLoaderEncodingLimitsTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Write supported BOM encodings"), Files.Write(TEXT("encodings/utf8.json"), LoaderSpell(TEXT("Invented Beacon Ω")), FFileHelper::EEncodingOptions::ForceUTF8) && Files.Write(TEXT("encodings/utf16.json"), LoaderSpell(TEXT("Invented Prism Ω")), FFileHelper::EEncodingOptions::ForceUnicode))) { return false; }
	auto Request = Files.Request(); Request.SpellFiles = {TEXT("encodings/utf8.json"), TEXT("encodings/utf16.json")};
	FDnd5eSpellCatalog Catalog;
	auto Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Engine decoding accepts both BOM forms"), Result.Status == EDnd5eJsonReadStatus::Success && Result.SpellCount == 2)) { return false; }
	constexpr int32 FileLimit = 16777216;
	const FString Prefix = TEXT("{\"spell\":[]}");
	const FString Exact = Prefix + FString::ChrN(FileLimit - Prefix.Len(), TEXT(' '));
	if (!TestTrue(TEXT("Write an exact byte-limit file"), Files.Write(TEXT("limits/part-0.json"), Exact))) { return false; }
	TestEqual(TEXT("Fixture has the intended byte length"), IFileManager::Get().FileSize(*FPaths::Combine(Files.Root, TEXT("limits/part-0.json"))), static_cast<int64>(FileLimit));
	Request.SpellFiles = {TEXT("limits/part-0.json")};
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Per-file byte boundary is inclusive"), Result.Status == EDnd5eJsonReadStatus::Success && Result.SpellCount == 0);
	if (!TestTrue(TEXT("Write oversized file without allocating its contents"), Files.SizedFile(TEXT("limits/too-large.json"), static_cast<int64>(FileLimit) + 1))) { return false; }
	Request.SpellFiles = {TEXT("limits/too-large.json")};
	HasLoadError(*this, FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog), TEXT("Dnd5e.Json.ResourceLimitExceeded"), TEXT("limits/too-large.json"));
	Request.SpellFiles = {TEXT("limits/part-0.json")};
	for (int32 Index = 1; Index < 4; ++Index)
	{
		const FString Relative = FString::Printf(TEXT("limits/part-%d.json"), Index);
		if (!TestTrue(TEXT("Write additional bounded document"), Files.Write(Relative, Exact))) { return false; }
		Request.SpellFiles.Add(Relative);
	}
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Aggregate byte boundary is inclusive"), Result.Status == EDnd5eJsonReadStatus::Success && Catalog.GetSpellCount() == 0);
	if (!TestTrue(TEXT("Write lookup beyond aggregate capacity"), Files.Write(TEXT("generated/over-budget.json"), TEXT("{}")))) { return false; }
	Request.bHasAvailabilityLookup = true; Request.AvailabilityFile = TEXT("generated/over-budget.json");
	HasLoadError(*this, FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog), TEXT("Dnd5e.Json.ResourceLimitExceeded"), TEXT("generated/over-budget.json"));
	Request = Files.Request(); Request.SpellFiles = {TEXT("encodings/utf8.json"), TEXT("encodings/utf16.json")};
	Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Byte budget belongs to one load, not a persistent global"), Result.Status == EDnd5eJsonReadStatus::Success && Result.SpellCount == 2);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLoaderBlueprintTest, "Dnd5e.Blueprint.SpellCatalog.LoadFiles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eLoaderBlueprintTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Write reflected-load fixture"), Files.Write(TEXT("spells/first.json"), LoaderSpell()))) { return false; }
	TStrongObjectPtr<UDnd5eSpellCatalogObject> Catalog(NewObject<UDnd5eSpellCatalogObject>());
	UFunction* Function = UDnd5eJsonSpellCatalogLibrary::StaticClass()->FindFunctionByName(TEXT("LoadSpellCatalog"));
	if (!TestNotNull(TEXT("Reflected loader exists"), Function)) { return false; }
	auto* ObjectProperty = FindFProperty<FObjectPropertyBase>(Function, TEXT("CatalogObject"));
	auto* RequestProperty = FindFProperty<FStructProperty>(Function, TEXT("Request"));
	auto* ResultProperty = FindFProperty<FStructProperty>(Function, TEXT("ReturnValue"));
	if (!TestNotNull(TEXT("Object parameter"), ObjectProperty) || !TestNotNull(TEXT("Request parameter"), RequestProperty) || !TestNotNull(TEXT("Result parameter"), ResultProperty)) { return false; }
	if (!TestTrue(TEXT("Reflected storage types match"), ObjectProperty->PropertyClass == UDnd5eSpellCatalogObject::StaticClass() && RequestProperty->Struct == FDnd5eJsonSpellCatalogLoadRequest::StaticStruct() && ResultProperty->Struct == FDnd5eJsonSpellCatalogBuildResult::StaticStruct())) { return false; }
	FStructOnScope Frame(Function);
	ObjectProperty->SetObjectPropertyValue_InContainer(Frame.GetStructMemory(), Catalog.Get());
	const auto Request = Files.Request();
	auto* ReflectedRequest = RequestProperty->ContainerPtrToValuePtr<FDnd5eJsonSpellCatalogLoadRequest>(Frame.GetStructMemory());
	*ReflectedRequest = Request;
	GetMutableDefault<UDnd5eJsonSpellCatalogLibrary>()->ProcessEvent(Function, Frame.GetStructMemory());
	const auto* Result = ResultProperty->ContainerPtrToValuePtr<FDnd5eJsonSpellCatalogBuildResult>(Frame.GetStructMemory());
	TestTrue(TEXT("Reflected load installs into the supplied object"), Result->Status == EDnd5eJsonReadStatus::Success && Result->SpellCount == 1 && Catalog->GetSpellCount() == 1);
	TestTrue(TEXT("Reflected call preserves its input"), Equal(FDnd5eJsonSpellCatalogLoadRequest::StaticStruct(), ReflectedRequest, &Request));
	const auto Null = UDnd5eJsonSpellCatalogLibrary::LoadSpellCatalog(nullptr, FDnd5eJsonSpellCatalogLoadRequest{});
	HasLoadError(*this, Null, TEXT("Dnd5e.Json.InvalidCatalogObject"), TEXT(""));
	TestEqual(TEXT("Invalid target is checked before an empty request"), Null.Diagnostics.Num(), 1);
	return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eExternalLoaderTest, "Dnd5e.Json.ExternalLoader", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FDnd5eExternalLoaderTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	FString Directory;
	if (FParse::Value(FCommandLine::Get(), TEXT("Dnd5eJsonSmokeDirectory="), Directory))
	{
		Names.Add(TEXT("ReadSelectedDirectory")); Commands.Add(Directory);
	}
}
bool FDnd5eExternalLoaderTest::RunTest(const FString& Parameters)
{
	FDnd5eJsonSpellCatalogLoadRequest Request;
	Request.DatasetRoot = FPaths::ConvertRelativePathToFull(Parameters);
	FPaths::NormalizeDirectoryName(Request.DatasetRoot);
	Request.DatasetNamespace = TEXT("external-file-audit");
	IFileManager::Get().FindFiles(Request.SpellFiles, *FPaths::Combine(Request.DatasetRoot, TEXT("spells-*.json")), true, false);
	Request.SpellFiles.Sort();
	if (!TestFalse(TEXT("Caller-selected directory contains spell files"), Request.SpellFiles.IsEmpty())) { return false; }
	int32 ExpectedRecords = 0;
	for (const auto& Relative : Request.SpellFiles)
	{
		FString Text;
		if (!TestTrue(TEXT("Read selected source to count expected entries independently"), FFileHelper::LoadFileToString(Text, *FPaths::Combine(Request.DatasetRoot, Relative)))) { return false; }
		TSharedPtr<FJsonObject> Root;
		if (!TestTrue(TEXT("Source has an object root"), FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root))) { return false; }
		const TArray<TSharedPtr<FJsonValue>>* Spells = nullptr;
		if (!TestTrue(TEXT("Source has a spell array"), Root->TryGetArrayField(TEXT("spell"), Spells) && Spells)) { return false; }
		ExpectedRecords += Spells->Num();
	}
	FDnd5eSpellCatalog Catalog;
	const auto Result = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, Catalog);
	for (const auto& Diagnostic : Result.Diagnostics)
	{
		if (Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error) { AddError(Diagnostic.Code.ToString() + TEXT(" at ") + Diagnostic.RelativeFilePath + Diagnostic.JsonPointer); }
	}
	TestTrue(TEXT("Real selected files load through the bounded filesystem API"), Result.Status == EDnd5eJsonReadStatus::Success);
	TestEqual(TEXT("Every selected record installs"), Catalog.GetSpellCount(), ExpectedRecords);
	TestEqual(TEXT("Result reports the installed count"), Result.SpellCount, ExpectedRecords);
	for (const auto& Id : Catalog.GetSpellIds())
	{
		FDnd5eSpell Spell;
		if (!TestTrue(TEXT("Loaded identity resolves"), Catalog.TryGetSpell(Id, Spell) && !Spell.Header.Provenance.IsEmpty())) { return false; }
		TestTrue(TEXT("Provenance uses a selected relative label"), Request.SpellFiles.Contains(Spell.Header.Provenance[0].RelativeFilePath));
		TestFalse(TEXT("No availability file was supplied to this audit"), Spell.bHasAvailabilityData);
	}
	AddInfo(FString::Printf(TEXT("File loader installed %d records from %d explicitly selected files; returned diagnostics remain API data. No source passages are logged."), Catalog.GetSpellCount(), Request.SpellFiles.Num()));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOfflineItemLoaderTest, "Dnd5e.Items.Loader.OfflineCatalogs", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOfflineItemLoaderTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Write temporary offline fixtures"),
		Files.Write(TEXT("items-base.json"), TEXT(R"({"baseitem":[{"name":"Blade","source":"SYN","rarity":"none","type":"M|SYN"}],
			"itemType":[{"name":"Invented Melee","source":"SYN","abbreviation":"M"}]})")) &&
		Files.Write(TEXT("items.json"), TEXT(R"({"item":[{"name":"Compass","source":"SYN","rarity":"rare"}]})")) &&
		Files.Write(TEXT("variants.json"), TEXT(R"({"magicvariant":[{"name":"Pattern","requires":[{"type":"M|SYN"}],
			"inherits":{"source":"SYN","rarity":"rare","namePrefix":"Enchanted "}}]})")) &&
		Files.Write(TEXT("fluff.json"), TEXT(R"({"itemFluff":[{"name":"Enchanted Blade","source":"SYN","entries":["Invented lore."]}]})"))))
	{
		return false;
	}

	FDnd5eJsonItemCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("classic");
	Request.BaseFiles = {TEXT("items-base.json")};
	Request.DefinitionFiles = Request.BaseFiles;
	Request.ItemFiles = {TEXT("items.json")};
	Request.VariantFiles = {TEXT("variants.json")};
	Request.VariantSelections.Add({0, 0, 0, 0});
	Request.SupplementFiles = {TEXT("fluff.json")};
	const auto Classic = UDnd5eJsonItemCatalogLoader::LoadItemCatalog(Request);
	if (!TestTrue(TEXT("One shared file supplies both base items and definitions"),
		Classic.Status == EDnd5eJsonReadStatus::Success && Classic.ItemCatalog && Classic.DefinitionCatalog &&
		Classic.RecordCount == 3 && Classic.DefinitionCount == 1)) { return false; }
	TStrongObjectPtr<UDnd5eItemCatalogObject> Items(Classic.ItemCatalog.Get());
	TStrongObjectPtr<UDnd5eItemDefinitionCatalogObject> Definitions(Classic.DefinitionCatalog.Get());

	TArray<FDnd5eRecordId> Ids;
	TArray<FDnd5eDiagnostic> Diagnostics;
	FDnd5eItem Item;
	if (!TestTrue(TEXT("Offline variant retains identity, provenance and supplement"),
		Items->QueryRecordIds({}, Ids, Diagnostics) && Ids.Num() == 3 &&
		Items->TryGetItem(Ids[2], Item) && Item.Header.DisplayName == TEXT("Enchanted Blade") &&
		Item.bHasSupplementaryContent && Item.BaseItemId == Ids[0])) { return false; }
	if (!TestTrue(TEXT("Base item retains its relative filename"),
		Items->TryGetItem(Ids[0], Item) && Item.Header.Provenance.Num() == 1 &&
		Item.Header.Provenance[0].RelativeFilePath == TEXT("items-base.json"))) { return false; }
	TestTrue(TEXT("Type selector matches a definition from the same file"),
		Definitions->MatchDefinitionSelector(TEXT("classic"), Item.Type, Ids, Diagnostics) == EDnd5eItemDefinitionMatchStatus::Matched &&
		Ids.Num() == 1 && Ids[0].DatasetNamespace == TEXT("classic"));

	Request.DatasetNamespace = TEXT("modern");
	Request.DefinitionFiles.Reset();
	const auto Modern = UDnd5eJsonItemCatalogLoader::LoadItemCatalog(Request);
	TestTrue(TEXT("A second load returns new objects and can omit definitions"),
		Modern.Status == EDnd5eJsonReadStatus::Success && Modern.ItemCatalog && Modern.DefinitionCatalog &&
		Modern.ItemCatalog.Get() != Items.Get() && Modern.DefinitionCatalog.Get() != Definitions.Get() && Modern.DefinitionCount == 0 &&
		Modern.ItemCatalog->QueryRecordIds({}, Ids, Diagnostics) && Ids.Num() == 3 && Ids[0].DatasetNamespace == TEXT("modern"));
	TestTrue(TEXT("Previously returned catalogs remain available"),
		Items->QueryRecordIds({}, Ids, Diagnostics) && Ids.Num() == 3 && Ids[0].DatasetNamespace == TEXT("classic") &&
		Definitions->GetDefinitionCount() == 1);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOfflineItemLoaderFailureTest, "Dnd5e.Items.Loader.NoPartialResult", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOfflineItemLoaderFailureTest::RunTest(const FString& Parameters)
{
	FLoaderFiles Files;
	if (!TestTrue(TEXT("Write valid and malformed fixtures"),
		Files.Write(TEXT("items.json"), TEXT(R"({"item":[{"name":"Compass","source":"SYN","rarity":"rare"}]})")) &&
		Files.Write(TEXT("definitions.json"), TEXT(R"({"itemType":[{"name":"Melee","source":"SYN","abbreviation":"M"}]})")) &&
		Files.Write(TEXT("broken.json"), TEXT("[")))) { return false; }
	FDnd5eJsonItemCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("offline");
	Request.ItemFiles = {TEXT("items.json")};
	Request.DefinitionFiles = {TEXT("definitions.json")};
	const auto Original = UDnd5eJsonItemCatalogLoader::LoadItemCatalog(Request);
	if (!TestTrue(TEXT("Initial load succeeds"), Original.Status == EDnd5eJsonReadStatus::Success &&
		Original.ItemCatalog && Original.DefinitionCatalog)) { return false; }
	TStrongObjectPtr<UDnd5eItemCatalogObject> Items(Original.ItemCatalog.Get());
	TStrongObjectPtr<UDnd5eItemDefinitionCatalogObject> Definitions(Original.DefinitionCatalog.Get());
	struct FFailure
	{
		TArray<FString> ItemFiles;
		const TCHAR* RelativePath;
		const TCHAR* Code;
	};
	for (const auto& Case : {
		FFailure{{TEXT("items.json"), TEXT("items.json")}, TEXT("items.json"), TEXT("Dnd5e.Json.Load.DuplicateFile")},
		FFailure{{TEXT("../items.json")}, TEXT("../items.json"), TEXT("Dnd5e.Json.InvalidContext")},
		FFailure{{TEXT("missing.json")}, TEXT("missing.json"), TEXT("Dnd5e.Json.Load.FileReadFailed")},
		FFailure{{TEXT("broken.json")}, TEXT("broken.json"), nullptr}})
	{
		Request.ItemFiles = Case.ItemFiles;
		const auto Failed = UDnd5eJsonItemCatalogLoader::LoadItemCatalog(Request);
		TestTrue(Case.RelativePath, Failed.Status == EDnd5eJsonReadStatus::Failure && !Failed.ItemCatalog &&
			!Failed.DefinitionCatalog && Failed.RecordCount == 0 && Failed.DefinitionCount == 0 &&
			Failed.Diagnostics.ContainsByPredicate([&Case](const auto& Diagnostic)
			{
				return Diagnostic.RelativeFilePath == Case.RelativePath && Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error &&
					(!Case.Code || Diagnostic.Code == FName(Case.Code));
			}));
	}
	TestTrue(TEXT("Failed requests cannot affect the retained objects"), Items->GetRecordCount() == 1 &&
		Definitions->GetDefinitionCount() == 1);
	return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLegendaryGroupLoaderTest, "Dnd5e.Bestiary.Loader.LegendaryGroups",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eLegendaryGroupLoaderTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	if (!TestTrue(TEXT("Write creature and legendary group fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"({"SYN":"creatures.json"})")) &&
		Files.Write(TEXT("creatures.json"), TEXT(R"({"monster":[
			{"name":"Scout","source":"SYN","size":["M"],"type":"beast","legendaryGroup":{"name":"Shared","source":"NEW"}},
			{"name":"Copy Scout","source":"SYN","size":["M"],"type":"beast","legendaryGroup":{"name":"Copied","source":"COPY"}},
			{"name":"Missing Scout","source":"SYN","size":["M"],"type":"beast","legendaryGroup":{"name":"Shared","source":"MISSING"}}
		]})")) &&
		Files.Write(TEXT("legendarygroups.json"), TEXT(R"({"legendaryGroup":[
			{"name":"Copied","source":"COPY","regionalEffects":["Child effect"],
				"_copy":{"name":"Intermediate","source":"NEW","_mod":{"lairActions":{"mode":"prependArr","items":["First rule"]}}}},
			{"name":"Intermediate","source":"NEW",
				"_copy":{"name":"Shared","source":"NEW","_mod":{"lairActions":{"mode":"appendArr","items":["Last rule"]}}}},
			{"name":"Shared","source":"OLD","lairActions":["Wrong publication"],"regionalEffects":["Old effect"]},
			{"name":"Shared","source":"NEW","page":5,
				"lairActions":["New lair rule"],"regionalEffects":["New regional effect"],"mythicEncounter":["New encounter"]}
		]})"))))
	{
		return false;
	}

	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("legendary-group-test");
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Direct and unresolved group references can be published together"),
		Loaded.Status == EDnd5eJsonReadStatus::Success && Loaded.CreatureCount == 3))
	{
		for (const auto& Diagnostic : Loaded.Diagnostics) { AddInfo(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
		for (const auto& Document : Loaded.Documents)
		{
			for (const auto& Row : Document.Rows)
			{
				for (const auto& Diagnostic : Row.Diagnostics) { AddInfo(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
			}
		}
		return false;
	}

	FDnd5eCreature Scout;
	FDnd5eCreatureQuery Query;
	Query.Name = TEXT("Scout");
	const auto ScoutIds = Catalog.QueryCreatureIds(Query);
	if (!TestTrue(TEXT("Retrieve the first creature"), ScoutIds.Num() == 1 && Catalog.TryGetCreature(ScoutIds[0], Scout))) { return false; }
	const auto& Group = Scout.LegendaryGroup;
	TestTrue(TEXT("All three typed rule fields come from the exact group source"),
		Group.bHasDefinition && Group.SourceId == TEXT("NEW") && Group.LairActions.Num() == 1 &&
		Group.RegionalEffects.Num() == 1 && Group.MythicEncounter.Num() == 1 &&
		Group.DefinitionOrigin.RelativeFilePath == TEXT("legendarygroups.json") &&
		Group.DefinitionOrigin.JsonPointer == TEXT("/legendaryGroup/3") && Group.DefinitionOrigin.Page.Number == 5);
	Query.Name = TEXT("Copy Scout");
	FDnd5eCreature Copy;
	const auto CopyIds = Catalog.QueryCreatureIds(Query);
	if (!TestTrue(TEXT("Retrieve the copied group's creature"), CopyIds.Num() == 1 && Catalog.TryGetCreature(CopyIds[0], Copy))) { return false; }
	const auto& Copied = Copy.LegendaryGroup;
	TestTrue(TEXT("Two-hop inheritance preserves prepend, parent, append order and authorship"),
		Copied.bHasDefinition && Copied.LairActions.Num() == 3 &&
		Copied.LairActions[0].Metadata.JsonPointer == TEXT("/legendaryGroup/0/_copy/_mod/lairActions/items/0") &&
		Copied.LairActions[0].Metadata.SourceId == TEXT("COPY") &&
		Copied.LairActions[1].Metadata.JsonPointer == TEXT("/legendaryGroup/3/lairActions/0") &&
		Copied.LairActions[2].Metadata.JsonPointer == TEXT("/legendaryGroup/1/_copy/_mod/lairActions/items/0"));
	TestTrue(TEXT("An explicitly authored regional field replaces its parent"),
		Copied.RegionalEffects.Num() == 1 &&
		Copied.RegionalEffects[0].Metadata.JsonPointer == TEXT("/legendaryGroup/0/regionalEffects/0"));
	for (const TCHAR* Pointer : {TEXT("/monster/2/legendaryGroup")})
	{
		TestTrue(TEXT("Unattached group warns at the creature reference"),
			Loaded.Diagnostics.ContainsByPredicate([Pointer](const FDnd5eDiagnostic& Diagnostic)
			{
				return Diagnostic.Severity == EDnd5eDiagnosticSeverity::Warning &&
					Diagnostic.RelativeFilePath == TEXT("creatures.json") && Diagnostic.JsonPointer == Pointer;
			}));
	}

	if (!TestTrue(TEXT("Write a group with a missing parent"),
		Files.Write(TEXT("legendarygroups.json"), TEXT(R"({"legendaryGroup":[
			{"name":"Copied","source":"COPY","_copy":{"name":"Absent","source":"NEW"}}
		]})")))) { return false; }
	FDnd5eCreatureCatalog MissingParentCatalog;
	const auto MissingParent = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, MissingParentCatalog);
	TestTrue(TEXT("Missing parents leave readable unresolved references"),
		MissingParent.Status == EDnd5eJsonReadStatus::Success &&
		MissingParentCatalog.TryGetCreature(CopyIds[0], Copy) &&
		Copy.LegendaryGroup.Name == TEXT("Copied") && !Copy.LegendaryGroup.bHasDefinition &&
		MissingParent.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& D)
		{
			return D.JsonPointer == TEXT("/legendaryGroup/0/_copy") && D.Severity == EDnd5eDiagnosticSeverity::Warning;
		}));

	if (!TestTrue(TEXT("Write a circular group copy"),
		Files.Write(TEXT("legendarygroups.json"), TEXT(R"({"legendaryGroup":[
			{"name":"Copied","source":"COPY","_copy":{"name":"Loop","source":"NEW"}},
			{"name":"Loop","source":"NEW","_copy":{"name":"Copied","source":"COPY"}}
		]})")))) { return false; }
	const auto Cycle = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("A cycle leaves the previously published copied definition intact"),
		Cycle.Status == EDnd5eJsonReadStatus::Failure &&
		Catalog.TryGetCreature(CopyIds[0], Copy) && Copy.LegendaryGroup.LairActions.Num() == 3);

	if (!TestTrue(TEXT("Write malformed group document"), Files.Write(TEXT("legendarygroups.json"), TEXT(R"({"legendaryGroup":false})"))))
	{
		return false;
	}
	const auto Invalid = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("A malformed group document leaves the active catalog intact"),
		Invalid.Status == EDnd5eJsonReadStatus::Failure && Catalog.GetCreatureCount() == 3 &&
		Catalog.TryGetCreature(ScoutIds[0], Scout) && Scout.LegendaryGroup.bHasDefinition);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLegendaryGroupVersionTest, "Dnd5e.Bestiary.Loader.LegendaryGroupVersion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eLegendaryGroupVersionTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	if (!TestTrue(TEXT("Write version and template fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"({"SYN":"creatures.json"})")) &&
		Files.Write(TEXT("creatures.json"), TEXT(R"({"monster":[
			{"name":"Base Scout","source":"SYN","size":["M"],"type":"beast","legendaryGroup":{"name":"Shared","source":"BASE"}},
			{"name":"Version Scout","source":"SYN","size":["M"],"type":"beast","legendaryGroup":{"name":"Variant","source":"VER"}}
		]})")) &&
		Files.Write(TEXT("legendarygroups.json"), TEXT(R"({"legendaryGroup":[
			{"name":"Shared","source":"BASE","lairActions":["Base lair rule"],"_versions":[
				{"name":"Variant","source":"VER","_templates":[{"name":"Overlay","source":"TPL"}]}
			]}
		]})")) &&
		Files.Write(TEXT("template.json"), TEXT(R"({"monsterTemplate":[],"legendaryGroupTemplate":[
			{"name":"Overlay","source":"TPL","apply":{"_mod":{"lairActions":{"mode":"appendArr","items":["Template addition"]}}}}
		]})")))) { return false; }

	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("group-version-test");
	Request.TemplateFile = TEXT("template.json");
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Publish the two creatures"), Loaded.Status == EDnd5eJsonReadStatus::Success && Loaded.CreatureCount == 2))
	{
		for (const auto& D : Loaded.Diagnostics) { AddInfo(D.RelativeFilePath + TEXT(" ") + D.JsonPointer + TEXT(" ") + D.Message); }
		return false;
	}
	FDnd5eCreature Base, Version;
	const auto Ids = Catalog.QueryCreatureIds({});
	if (!TestTrue(TEXT("Read both creatures"), Ids.Num() == 2 && Catalog.TryGetCreature(Ids[0], Base) &&
		Catalog.TryGetCreature(Ids[1], Version))) { return false; }

	TestTrue(TEXT("The parent remains unchanged"), Base.LegendaryGroup.Name == TEXT("Shared") &&
		Base.LegendaryGroup.bHasDefinition && Base.LegendaryGroup.LairActions.Num() == 1);
	const auto& Group = Version.LegendaryGroup;
	TestTrue(TEXT("The version uses its own identity and preserves base and template origins"),
		Group.Name == TEXT("Variant") && Group.SourceId == TEXT("VER") && Group.bHasDefinition &&
		Group.DefinitionOrigin.JsonPointer == TEXT("/legendaryGroup/0/_versions/0") && Group.LairActions.Num() == 2 &&
		Group.LairActions[0].Metadata.RelativeFilePath == TEXT("legendarygroups.json") &&
		Group.LairActions[0].Metadata.JsonPointer == TEXT("/legendaryGroup/0/lairActions/0") &&
		Group.LairActions[1].Metadata.RelativeFilePath == TEXT("template.json") &&
		Group.LairActions[1].Metadata.SourceId == TEXT("TPL") &&
		Group.LairActions[1].Metadata.JsonPointer == TEXT("/legendaryGroupTemplate/0/apply/_mod/lairActions/items/0"));

	Request.TemplateFile.Reset();
	FDnd5eCreatureCatalog NoTemplate;
	const auto Missing = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, NoTemplate);
	TestTrue(TEXT("A missing template leaves the version unresolved with a diagnostic at its reference"),
		Missing.Status == EDnd5eJsonReadStatus::Success && NoTemplate.TryGetCreature(Ids[1], Version) &&
		Version.LegendaryGroup.Name == TEXT("Variant") && !Version.LegendaryGroup.bHasDefinition &&
		Missing.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& D)
		{
			return D.Severity == EDnd5eDiagnosticSeverity::Warning &&
				D.JsonPointer == TEXT("/legendaryGroup/0/_versions/0/_templates/0");
		}));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eJsonCreatureLoaderTest, "Dnd5e.Bestiary.Loader.Indexed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eJsonCreatureLoaderTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	if (!TestTrue(TEXT("Write indexed creature fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"json({"B":"z-parent.json","A":"a-child.json","ALIAS":"z-parent.json"})json")) &&
		Files.Write(TEXT("z-parent.json"), TEXT(R"json({"monster":[
			{"name":"Parent","source":"B","size":["M"],"type":"beast","languages":["Original"]}
		]})json")) &&
		Files.Write(TEXT("a-child.json"), TEXT(R"json({"monster":[
			{"name":"Child","source":"A","_copy":{"name":"Parent","source":"B","_templates":[{"name":"Language","source":"SYN"}]}}
		]})json")) &&
		Files.Write(TEXT("template.json"), TEXT(R"json({"monsterTemplate":[
			{"name":"Language","source":"SYN","apply":{"_mod":{"languages":{"mode":"appendIfNotExistsArr","items":"Added"}}}}
		]})json"))))
	{
		return false;
	}

	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("loader-bestiary");
	Request.TemplateFile = TEXT("template.json");
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Load deduplicates files and publishes the batch"), Loaded.Status == EDnd5eJsonReadStatus::Success &&
		Loaded.CreatureCount == 2 && Loaded.Documents.Num() == 2 && Catalog.GetCreatureCount() == 2))
	{
		return false;
	}

	const auto Ids = Catalog.QueryCreatureIds({});
	FDnd5eCreature Child;
	TestTrue(TEXT("Sorted inputs resolve a later parent and apply the selected template"),
		Ids.Num() == 2 && Catalog.TryGetCreature(Ids[0], Child) && Child.Header.DisplayName == TEXT("Child") &&
		Child.Languages.Num() == 2 && Child.Languages[1] == TEXT("Added"));


	const auto MissingObject = UDnd5eJsonCreatureCatalogLibrary::LoadCreatureCatalog(nullptr, Request);
	TestTrue(TEXT("Blueprint load rejects a null catalog object"),
		MissingObject.Status == EDnd5eJsonReadStatus::Failure && MissingObject.Diagnostics.Num() == 1 &&
		MissingObject.Diagnostics[0].Code == FName(TEXT("Dnd5e.Json.InvalidCatalogObject")));

	const TStrongObjectPtr<UDnd5eCreatureCatalogObject> CatalogObject(NewObject<UDnd5eCreatureCatalogObject>());
	const auto Wrapped = UDnd5eJsonCreatureCatalogLibrary::LoadCreatureCatalog(CatalogObject.Get(), Request);
	FDnd5eCreatureQuery Query;
	Query.Name = TEXT("Child");
	const auto WrappedIds = CatalogObject->QueryCreatureIds(Query);
	FDnd5eCreature WrappedChild;
	TestTrue(TEXT("Blueprint wrapper loads and retrieves the assembled copy"),
		Wrapped.Status == EDnd5eJsonReadStatus::Success && Wrapped.CreatureCount == 2 &&
		CatalogObject->GetCreatureCount() == 2 && WrappedIds.Num() == 1 &&
		CatalogObject->TryGetCreature(WrappedIds[0], WrappedChild) && WrappedChild.Languages == Child.Languages);

	if (!TestTrue(TEXT("Write invalid template"), Files.Write(TEXT("template.json"), TEXT(R"json({"monsterTemplate":false})json"))))
	{
		return false;
	}
	const auto Invalid = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Invalid template keeps diagnostics and the active catalog"),
		Invalid.Status == EDnd5eJsonReadStatus::Failure && Invalid.CreatureCount == 0 &&
		Invalid.Documents.Num() == 2 && !Invalid.Documents[0].Diagnostics.IsEmpty() &&
		Catalog.QueryCreatureIds({}) == Ids);


	const auto WrappedFailure = UDnd5eJsonCreatureCatalogLibrary::LoadCreatureCatalog(CatalogObject.Get(), Request);
	TestTrue(TEXT("Blueprint result carries template and row diagnostics and keeps active records"),
		WrappedFailure.Status == EDnd5eJsonReadStatus::Failure && WrappedFailure.CreatureCount == 0 &&
		WrappedFailure.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
		{
			return Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error &&
				Diagnostic.RelativeFilePath == TEXT("template.json") && Diagnostic.JsonPointer == TEXT("/monsterTemplate");
		}) &&
		WrappedFailure.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
		{
			return Diagnostic.RelativeFilePath == TEXT("a-child.json") &&
				Diagnostic.JsonPointer == TEXT("/monster/0/_copy/_templates");
		}) &&
		CatalogObject->QueryCreatureIds(Query) == WrappedIds);

	if (!TestTrue(TEXT("Write traversal fixture"),
		Files.Write(TEXT("index.json"), TEXT(R"json({"A":"../outside.json"})json"))))
	{
		return false;
	}
	const auto Traversal = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Invalid file path keeps the active catalog"),
		Traversal.Status == EDnd5eJsonReadStatus::Failure && !Traversal.Diagnostics.IsEmpty() &&
		Traversal.Documents.IsEmpty() && Catalog.QueryCreatureIds({}) == Ids);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryEditorSessionTest, "Dnd5e.Bestiary.Editor.DatasetSession",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryEditorSessionTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	const TStrongObjectPtr<UDnd5eEditorBestiaryDatasetSettings> Settings(NewObject<UDnd5eEditorBestiaryDatasetSettings>());
	Settings->DatasetRoot.Path = Files.Root;
	Settings->LoreFile.FilePath.Reset();
	Settings->bUseLoreIndex = false;
	Settings->DatasetNamespace = TEXT("editor-session-test");
	Settings->TemplateFile.FilePath = FPaths::Combine(Files.Root, TEXT("template.json"));
	const auto Request = Settings->MakeLoadRequest();
	TestEqual(TEXT("Absolute picker path becomes relative to the dataset"), Request.TemplateFile, FString(TEXT("template.json")));

	int32 Changes = 0;
	const TStrongObjectPtr<UDnd5eEditorBestiaryDatasetSubsystem> Session(NewObject<UDnd5eEditorBestiaryDatasetSubsystem>());
	Session->OnCatalogChanged().AddLambda([&Changes]() { ++Changes; });
	TestTrue(TEXT("Failed first load leaves the session empty"),
		Session->LoadSelection(Request).Status == EDnd5eJsonReadStatus::Failure &&
		Session->GetCatalog() == nullptr && Session->GetCreatureCount() == 0 && Changes == 0);

	if (!TestTrue(TEXT("Write Bestiary session fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"json({"SYN":"creatures.json"})json")) &&
		Files.Write(TEXT("template.json"), TEXT(R"json({"monsterTemplate":[]})json")) &&
		Files.Write(TEXT("creatures.json"), TEXT(R"json({"monster":[{"name":"Invented Scout","source":"SYN","size":["M"],"type":"humanoid"}]})json"))))
	{
		return false;
	}

	if (!TestTrue(TEXT("First success publishes once"),
		Session->LoadSelection(Request).Status == EDnd5eJsonReadStatus::Success &&
		Session->GetCatalog() && Session->GetCreatureCount() == 1 && Changes == 1))
	{
		return false;
	}

	const auto* Catalog = Session->GetCatalog();
	const auto PublishedIds = Catalog->QueryCreatureIds({});
	TestTrue(TEXT("Successful reload keeps the catalog object and notifies listeners"),
		Session->LoadSelection(Request).Status == EDnd5eJsonReadStatus::Success &&
		Session->GetCatalog() == Catalog && Changes == 2);

	FDnd5eJsonCreatureCatalogLoadRequest Missing = Request;
	Missing.TemplateFile = TEXT("missing.json");
	TestTrue(TEXT("Failed reload records diagnostics and preserves the active publication"),
		Session->LoadSelection(Missing).Status == EDnd5eJsonReadStatus::Failure &&
		!Session->GetLastLoadResult().Diagnostics.IsEmpty() && Session->GetCatalog() == Catalog &&
		Catalog->QueryCreatureIds({}) == PublishedIds && Changes == 2);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryDirectLoreTest, "Dnd5e.Bestiary.Loader.DirectLore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryDirectLoreTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	const auto* ValidLore = TEXT(R"json({"monsterFluff":[
		{"name":"Invented Scout","source":"SYN-A","entries":["Lore for the first scout."],"images":[{"type":"image","href":{"type":"internal","path":"bestiary/SYN/scout.webp"}}]},
		{"name":"Invented Scout","source":"SYN-B","_copy":{"name":"Other","source":"SYN-B"}},
		{"name":"invented scout","source":"SYN-A","entries":["Different exact identity."]}
	]})json");
	if (!TestTrue(TEXT("Write indexed creature and lore fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"json({"SYN-A":"creatures.json","SYN-B":"creatures.json"})json")) &&
		Files.Write(TEXT("creatures.json"), TEXT(R"json({"monster":[
			{"name":"Invented Scout","source":"SYN-A","size":["M"],"type":"humanoid"},
			{"name":"Invented Scout","source":"SYN-B","size":["M"],"type":"humanoid"}
		]})json")) && Files.Write(TEXT("lore.json"), ValidLore)))
	{
		return false;
	}

	const TStrongObjectPtr<UDnd5eEditorBestiaryDatasetSettings> Settings(NewObject<UDnd5eEditorBestiaryDatasetSettings>());
	Settings->DatasetRoot.Path = Files.Root;
	Settings->TemplateFile.FilePath.Reset();
	Settings->bUseLoreIndex = false;
	Settings->DatasetNamespace = TEXT("lore-test");
	Settings->LoreFile.FilePath = FPaths::Combine(Files.Root, TEXT("lore.json"));
	const auto Request = Settings->MakeLoadRequest();
	TestEqual(TEXT("Editor picker supplies a dataset-relative lore file"), Request.LoreFile, FString(TEXT("lore.json")));

	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Optional lore publishes both creatures"), Loaded.Status == EDnd5eJsonReadStatus::Success &&
		Catalog.GetCreatureCount() == 2))
	{
		return false;
	}
	const auto Ids = Catalog.QueryCreatureIds({});
	FDnd5eCreature First;
	FDnd5eCreature Second;
	if (!TestTrue(TEXT("Read both same-name records by exact ID"), Ids.Num() == 2 &&
		Catalog.TryGetCreature(Ids[0], First) && Catalog.TryGetCreature(Ids[1], Second)))
	{
		return false;
	}
	TestTrue(TEXT("Only exact source and name attach, with original location and a typed image"),
		First.SupplementaryContent.Entries.Num() == 1 && First.SupplementaryContent.Images.Num() == 1 &&
		First.SupplementaryContent.Images[0].Metadata.JsonPointer == TEXT("/monsterFluff/0/images/0") &&
		First.Header.Provenance.Num() == 2 && First.Header.Provenance[1].RelativeFilePath == TEXT("lore.json") &&
		First.Header.Provenance[1].JsonPointer == TEXT("/monsterFluff/0") &&
		Second.SupplementaryContent.Entries.IsEmpty() && Second.Header.Provenance.Num() == 1);
	TestTrue(TEXT("Matched copy reports its own row"), Loaded.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
	{
		return Diagnostic.Severity == EDnd5eDiagnosticSeverity::Warning &&
			Diagnostic.RelativeFilePath == TEXT("lore.json") &&
			Diagnostic.JsonPointer == TEXT("/monsterFluff/1/_copy");
	}));

	if (!TestTrue(TEXT("Write duplicate identity"), Files.Write(TEXT("lore.json"), TEXT(R"json({"monsterFluff":[
		{"name":"Invented Scout","source":"SYN-A","entries":["Replacement lore."]},
		{"name":"Invented Scout","source":"SYN-A","entries":["Duplicate lore."]}
	]})json"))))
	{
		return false;
	}
	const auto Failure = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	FDnd5eCreature Preserved;
	TestTrue(TEXT("Duplicate lore fails and the published creature and lore survive"),
		Failure.Status == EDnd5eJsonReadStatus::Failure && Catalog.QueryCreatureIds({}) == Ids &&
		Catalog.TryGetCreature(Ids[0], Preserved) && Preserved.SupplementaryContent.Entries.Num() == 1 &&
		Preserved.Header.Provenance.Num() == 2);
	auto BadPath = Request;
	BadPath.LoreFile = TEXT("../outside.json");
	TestTrue(TEXT("Lore path traversal fails without replacing the catalog"),
		FDnd5eJsonCreatureCatalogLoader::LoadCatalog(BadPath, Catalog).Status == EDnd5eJsonReadStatus::Failure &&
		Catalog.QueryCreatureIds({}) == Ids);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryInheritedLoreTest, "Dnd5e.Bestiary.Loader.InheritedLore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryInheritedLoreTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	if (!TestTrue(TEXT("Write nested lore and primary fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"json({"SYN":"creatures.json"})json")) &&
		Files.Write(TEXT("creatures.json"), TEXT(R"json({"monster":[
			{"name":"Child","source":"SYN","size":["M"],"type":"humanoid"},
			{"name":"Reset","source":"SYN","size":["M"],"type":"humanoid"}
		]})json")) &&
		Files.Write(TEXT("lore.json"), TEXT(R"json({"monsterFluff":[
			{"name":"Child","source":"SYN","_copy":{"name":"Middle","source":"SYN","_mod":{"entries":[
				{"mode":"prependArr","items":"Child introduction."},
				{"mode":"appendArr","items":["Child ending."]}
			]}}},
			{"name":"Reset","source":"SYN","_copy":{"name":"Child","source":"SYN","_mod":{"entries":
				{"mode":"setProp","value":["Only replacement."]}
			}}},
			{"name":"Middle","source":"SYN","_copy":{"name":"Shared","source":"SYN","_mod":{"entries":
				{"mode":"prependArr","items":["Middle introduction."]}
			}}},
			{"name":"Shared","source":"SYN","entries":["Shared lore."]}
		]})json"))))
	{
		return false;
	}

	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("inherited-lore-test");
	Request.LoreFile = TEXT("lore.json");
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	if (!TestTrue(TEXT("Publish creatures with forward parent references"), Loaded.Status == EDnd5eJsonReadStatus::Success))
	{
		for (const auto& Diagnostic : Loaded.Diagnostics) { AddError(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
		return false;
	}

	const auto Ids = Catalog.QueryCreatureIds({});
	FDnd5eCreature Child;
	FDnd5eCreature Reset;
	if (!TestTrue(TEXT("Both creatures are available"), Ids.Num() == 2 &&
		Catalog.TryGetCreature(Ids[0], Child) && Catalog.TryGetCreature(Ids[1], Reset)))
	{
		return false;
	}

	const auto& Entries = Child.SupplementaryContent.Entries;
	if (TestEqual(TEXT("Inherited entries count"), Entries.Num(), 4))
	{
		const TCHAR* ExpectedText[] = {TEXT("Child introduction."), TEXT("Middle introduction."), TEXT("Shared lore."), TEXT("Child ending.")};
		const TCHAR* ExpectedPointer[] = {TEXT("/monsterFluff/0/_copy/_mod/entries/0/items"),
			TEXT("/monsterFluff/2/_copy/_mod/entries/items/0"), TEXT("/monsterFluff/3/entries/0"),
			TEXT("/monsterFluff/0/_copy/_mod/entries/1/items/0")};
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			TestEqual(TEXT("Entry order"), Dnd5eBrowserText::FormatDescription({Entries[Index]}).ToString(), FString(ExpectedText[Index]));
			TestTrue(TEXT("Entry keeps its authoring location"), Entries[Index].Metadata.RelativeFilePath == TEXT("lore.json") &&
				Entries[Index].Metadata.JsonPointer == ExpectedPointer[Index]);
		}
	}
	TestTrue(TEXT("Replacement clears inherited entries"), Reset.SupplementaryContent.Entries.Num() == 1 &&
		Dnd5eBrowserText::FormatDescription(Reset.SupplementaryContent.Entries).ToString() == TEXT("Only replacement."));

	if (!TestTrue(TEXT("Write a copy cycle"), Files.Write(TEXT("lore.json"), TEXT(R"json({"monsterFluff":[
		{"name":"Child","source":"SYN","_copy":{"name":"Shared","source":"SYN"}},
		{"name":"Shared","source":"SYN","_copy":{"name":"Child","source":"SYN"}}
	]})json"))))
	{
		return false;
	}
	const auto Failed = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	FDnd5eCreature Preserved;
	TestTrue(TEXT("Cycle is diagnosed and leaves the last published lore active"), Failed.Status == EDnd5eJsonReadStatus::Failure &&
		Failed.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
		{
			return Diagnostic.Message.Contains(TEXT("cycle")) && Diagnostic.RelativeFilePath == TEXT("lore.json");
		}) && Catalog.TryGetCreature(Ids[0], Preserved) && Preserved.SupplementaryContent.Entries.Num() == 4);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryLoreIndexTest, "Dnd5e.Bestiary.Loader.LoreIndex",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryLoreIndexTest::RunTest(const FString& Parameters)
{
	const FLoaderFiles Files;
	if (!TestTrue(TEXT("Write indexed lore fixtures"),
		Files.Write(TEXT("index.json"), TEXT(R"json({"SYN":"creatures.json"})json")) &&
		Files.Write(TEXT("creatures.json"), TEXT(R"json({"monster":[{"name":"Child","source":"SYN","size":["M"],"type":"humanoid"}]})json")) &&
		Files.Write(TEXT("fluff-index.json"), TEXT(R"json({"SYN":"a-child.json","ALIAS":"a-child.json","BASE":"z-parent.json"})json")) &&
		Files.Write(TEXT("a-child.json"), TEXT(R"json({"monsterFluff":[{"name":"Child","source":"SYN","_copy":{"name":"Shared","source":"BASE","_mod":{"entries":{"mode":"prependArr","items":"Child text."}}}}]})json")) &&
		Files.Write(TEXT("z-parent.json"), TEXT(R"json({"monsterFluff":[{"name":"Shared","source":"BASE","entries":["Shared text."]}]})json"))))
	{
		return false;
	}

	FDnd5eJsonCreatureCatalogLoadRequest Request;
	Request.DatasetRoot = Files.Root;
	Request.DatasetNamespace = TEXT("lore-index-test");
	Request.bUseLoreIndex = true;
	FDnd5eCreatureCatalog Catalog;
	const auto Loaded = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	const auto Ids = Catalog.QueryCreatureIds({});
	FDnd5eCreature Child;
	if (!TestTrue(TEXT("Indexed alias is read once and the child publishes"), Loaded.Status == EDnd5eJsonReadStatus::Success &&
		Ids.Num() == 1 && Catalog.TryGetCreature(Ids[0], Child)))
	{
		for (const auto& Diagnostic : Loaded.Diagnostics) { AddError(Diagnostic.RelativeFilePath + TEXT(" ") + Diagnostic.Message); }
		return false;
	}
	const auto& Entries = Child.SupplementaryContent.Entries;
	TestTrue(TEXT("Forward cross-file parent retains provenance and follows the child introduction"),
		Entries.Num() == 2 && Entries[0].Metadata.RelativeFilePath == TEXT("a-child.json") &&
		Entries[0].Metadata.JsonPointer == TEXT("/monsterFluff/0/_copy/_mod/entries/items") &&
		Entries[1].Metadata.RelativeFilePath == TEXT("z-parent.json") &&
		Entries[1].Metadata.JsonPointer == TEXT("/monsterFluff/0/entries/0"));

	Request.LoreFile = TEXT("a-child.json");
	const auto Conflict = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	TestTrue(TEXT("Conflicting settings reject the load"), Conflict.Status == EDnd5eJsonReadStatus::Failure &&
		Conflict.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
		{
			return Diagnostic.Code == FName(TEXT("Dnd5e.Json.Load.ConflictingLoreSelection"));
		}));
	Request.LoreFile.Reset();

	if (!TestTrue(TEXT("Write a duplicate in another indexed file"),
		Files.Write(TEXT("z-parent.json"), TEXT(R"json({"monsterFluff":[{"name":"Child","source":"SYN","entries":["Duplicate."]}]})json"))))
	{
		return false;
	}
	const auto Duplicate = FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request, Catalog);
	FDnd5eCreature Preserved;
	TestTrue(TEXT("Cross-file duplicate fails at the second file and preserves the published lore"),
		Duplicate.Status == EDnd5eJsonReadStatus::Failure &&
		Duplicate.Diagnostics.ContainsByPredicate([](const FDnd5eDiagnostic& Diagnostic)
		{
			return Diagnostic.RelativeFilePath == TEXT("z-parent.json") && Diagnostic.Message.Contains(TEXT("Duplicate creature lore identity"));
		}) && Catalog.TryGetCreature(Ids[0], Preserved) && Preserved.SupplementaryContent.Entries.Num() == 2);
	return !HasAnyErrors();
}

#endif
