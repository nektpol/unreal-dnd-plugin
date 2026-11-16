// Developed by Neko Creative Technologies

#include "Readers/Bestiary/Dnd5eJsonLegendaryGroupReader.h"
#include "Readers/Dnd5eJsonReaderInternal.h"

namespace
{
	using namespace Dnd5eJsonReader;

	FDnd5eRecordId MakeGroupKey(const FString& Namespace, const FString& Name, const FString& Source)
	{
		FDnd5eRecordId Key;
		Key.DatasetNamespace = Namespace;
		Key.SourceKey = EscapeIdentityComponent(Name) + TEXT("|") + EscapeIdentityComponent(Source);
		return Key;
	}

	bool ReadGroupBlocks(const FJsonObject& Object, const TCHAR* Field, const FString& Pointer,
		TArray<FDnd5eContentBlock>& Out, FReadState& State)
	{
		const auto Value = FindExactField(Object, Field);
		return !Value.IsValid() || ReadBlocks(Value, AppendPointer(Pointer, Field), Out, State);
	}

	bool ReadGroupDefinitions(const FDnd5eJsonDocument& Document, TMap<FDnd5eRecordId, FDnd5eCreatureLegendaryGroup>& Out,
		TArray<FDnd5eDiagnostic>& Diagnostics)
	{
		FReadState State{Document.Context, Document.JsonText, Diagnostics};
		TSharedPtr<FJsonValue> RootValue;
		TSharedPtr<FJsonObject> Root;
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!ValidateReadContext(State) || !ValidateDocumentText(State) || !PreflightJson(State) ||
			!ParseJsonDocument(RootValue, State) || !RequireObject(RootValue, TEXT(""), Root, State) ||
			!ReadRequiredArray(*Root, TEXT("legendaryGroup"), TEXT(""), Rows, State))
		{
			return false;
		}

		if (Rows->Num() > 4096)
		{
			return Fail(State, Codes::ResourceLimitExceeded, TEXT("/legendaryGroup"), TEXT("Too many legendary groups."));
		}

		for (int32 Index = 0; Index < Rows->Num(); ++Index)
		{
			const FString Pointer = AppendPointer(TEXT("/legendaryGroup"), FString::FromInt(Index));
			TSharedPtr<FJsonObject> Object;
			FDnd5eCreatureLegendaryGroup Group;
			if (!RequireObject((*Rows)[Index], Pointer, Object, State) ||
				!ReadRequiredString(*Object, TEXT("name"), Pointer, Group.Name, State) ||
				!ReadRequiredString(*Object, TEXT("source"), Pointer, Group.SourceId, State) ||
				!ValidateIdentityText(Group.Name, AppendPointer(Pointer, TEXT("name")), State) ||
				!ValidateIdentityText(Group.SourceId, AppendPointer(Pointer, TEXT("source")), State))
			{
				return false;
			}

			const auto Key = MakeGroupKey(Document.Context.DatasetNamespace, Group.Name, Group.SourceId);
			if (Out.Contains(Key))
			{
				return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Duplicate legendary group identity."));
			}
			State.SourceId = Group.SourceId;
			Group.DefinitionOrigin.SourceId = Group.SourceId;
			Group.DefinitionOrigin.RelativeFilePath = Document.Context.RelativeFilePath;
			Group.DefinitionOrigin.JsonPointer = Pointer;

			if (!FindExactField(*Object, TEXT("_copy")).IsValid())
			{
				const auto Page = FindExactField(*Object, TEXT("page"));
				if ((Page.IsValid() && !ReadPage(Page, AppendPointer(Pointer, TEXT("page")), Group.DefinitionOrigin.Page, State)) ||
					!ReadGroupBlocks(*Object, TEXT("lairActions"), Pointer, Group.LairActions, State) ||
					!ReadGroupBlocks(*Object, TEXT("regionalEffects"), Pointer, Group.RegionalEffects, State) ||
					!ReadGroupBlocks(*Object, TEXT("mythicEncounter"), Pointer, Group.MythicEncounter, State))
				{
					return false;
				}
				Group.bHasDefinition = true;
			}
			Out.Add(Key, MoveTemp(Group));
		}
		return true;
	}
}

bool Dnd5eJsonLegendaryGroupReader::ReadAndAttach(const FDnd5eJsonDocument& Document,
	TArray<FDnd5eCreature>& Creatures, TArray<FDnd5eDiagnostic>& Diagnostics)
{
	TMap<FDnd5eRecordId, FDnd5eCreatureLegendaryGroup> Groups;
	if (!ReadGroupDefinitions(Document, Groups, Diagnostics)) { return false; }

	for (FDnd5eCreature& Creature : Creatures)
	{
		auto& Reference = Creature.LegendaryGroup;
		if (Reference.Name.IsEmpty()) { continue; }

		const auto Key = MakeGroupKey(Creature.Header.RecordId.DatasetNamespace, Reference.Name, Reference.SourceId);
		const auto* Definition = Groups.Find(Key);
		if (Definition && Definition->bHasDefinition)
		{
			Reference = *Definition;
			continue;
		}

		auto& Diagnostic = Diagnostics.AddDefaulted_GetRef();
		Diagnostic.Severity = EDnd5eDiagnosticSeverity::Warning;
		Diagnostic.Code = Dnd5eJsonReader::Codes::UnresolvedReference;
		Diagnostic.Message = Definition
			? FString::Printf(TEXT("Legendary group %s|%s requires copy assembly."), *Reference.Name, *Reference.SourceId)
			: FString::Printf(TEXT("Legendary group %s|%s was not found."), *Reference.Name, *Reference.SourceId);
		if (!Creature.Header.Provenance.IsEmpty())
		{
			const auto& Origin = Creature.Header.Provenance[0];
			Diagnostic.RelativeFilePath = Origin.RelativeFilePath;
			Diagnostic.JsonPointer = Dnd5eJsonReader::AppendPointer(Origin.JsonPointer, TEXT("legendaryGroup"));
		}
	}
	return true;
}