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

	enum class EGroupState : uint8
	{
		Pending,
		Visiting,
		Resolved,
		Unavailable
	};

	struct FGroupRow
	{
		TSharedPtr<FJsonObject> Object;
		FDnd5eCreatureLegendaryGroup Group;
		EGroupState Status = EGroupState::Pending;
	};

	struct FGroupRuleField
	{
		const TCHAR* Name;
		TArray<FDnd5eContentBlock> FDnd5eCreatureLegendaryGroup::* Member;
	};

	constexpr FGroupRuleField GroupRuleFields[] = {
		{TEXT("lairActions"), &FDnd5eCreatureLegendaryGroup::LairActions},
		{TEXT("regionalEffects"), &FDnd5eCreatureLegendaryGroup::RegionalEffects},
		{TEXT("mythicEncounter"), &FDnd5eCreatureLegendaryGroup::MythicEncounter}
	};
	constexpr int32 MaxResolvedRuleBlocks = 4096;
	constexpr int32 MaxLegendaryGroupCopyDepth = 32;

	bool ReadGroupBlocks(const FJsonObject& Object, const TCHAR* Field, const FString& Pointer,
		TArray<FDnd5eContentBlock>& Out, FReadState& State)
	{
		const auto Value = FindExactField(Object, Field);
		if (!Value.IsValid() || Value->Type == EJson::Null) { return true; }
		return ReadBlocks(Value, AppendPointer(Pointer, Field), Out, State);
	}

	bool ReadGroupRow(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, FGroupRow& Row, FReadState& State)
	{
		auto& Group = Row.Group;
		if (!RequireObject(Value, Pointer, Row.Object, State) ||
			!ReadRequiredString(*Row.Object, TEXT("name"), Pointer, Group.Name, State) ||
			!ReadRequiredString(*Row.Object, TEXT("source"), Pointer, Group.SourceId, State) ||
			!ValidateIdentityText(Group.Name, AppendPointer(Pointer, TEXT("name")), State) ||
			!ValidateIdentityText(Group.SourceId, AppendPointer(Pointer, TEXT("source")), State))
		{
			return false;
		}

		State.SourceId = Group.SourceId;
		Group.DefinitionOrigin.SourceId = Group.SourceId;
		Group.DefinitionOrigin.RelativeFilePath = State.Context.RelativeFilePath;
		Group.DefinitionOrigin.JsonPointer = Pointer;
		const auto Page = FindExactField(*Row.Object, TEXT("page"));
		if (Page.IsValid() && !ReadPage(Page, AppendPointer(Pointer, TEXT("page")), Group.DefinitionOrigin.Page, State))
		{
			return false;
		}

		for (const FGroupRuleField& Field : GroupRuleFields)
		{
			auto& Blocks = Group.*Field.Member;
			if (!ReadGroupBlocks(*Row.Object, Field.Name, Pointer, Blocks, State)) { return false; }
			if (Blocks.Num() > MaxResolvedRuleBlocks)
			{
				return Fail(State, Codes::ResourceLimitExceeded, AppendPointer(Pointer, Field.Name),
					TEXT("Too many legendary group rule blocks."));
			}
		}
		return true;
	}

	bool ApplyGroupRuleOperation(const TSharedPtr<FJsonValue>& Value, const FString& Pointer,
		TArray<FDnd5eContentBlock>& Blocks, FReadState& State)
	{
		TSharedPtr<FJsonObject> Operation;
		FString Mode;
		if (!RequireObject(Value, Pointer, Operation, State) ||
			!CheckAllowedKeys(*Operation, {TEXT("mode"), TEXT("items")}, Pointer, State) ||
			!ReadRequiredString(*Operation, TEXT("mode"), Pointer, Mode, State))
		{
			return false;
		}
		const bool bPrepend = Mode.Equals(TEXT("prependArr"), ESearchCase::CaseSensitive);
		if (!bPrepend && !Mode.Equals(TEXT("appendArr"), ESearchCase::CaseSensitive))
		{
			return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("mode")),
				TEXT("Unsupported legendary group copy operation."));
		}

		TSharedPtr<FJsonValue> Items;
		TArray<FDnd5eContentBlock> Added;
		if (!ReadRequiredValue(*Operation, TEXT("items"), EJson::Array, Pointer, Items, State) ||
			!ReadBlocks(Items, AppendPointer(Pointer, TEXT("items")), Added, State))
		{
			return false;
		}
		if (Added.Num() > MaxResolvedRuleBlocks - Blocks.Num())
		{
			return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Too many assembled legendary group rules."));
		}

		if (bPrepend)
		{
			Added.Append(MoveTemp(Blocks));
			Blocks = MoveTemp(Added);
		}
		else
		{
			Blocks.Append(MoveTemp(Added));
		}
		return true;
	}

	bool ApplyGroupRuleModifiers(const FJsonObject& Copy, const FString& CopyPointer,
		FDnd5eCreatureLegendaryGroup& Group, FReadState& State)
	{
		if (!FindExactField(Copy, TEXT("_mod")).IsValid()) { return true; }

		const FString ModPointer = AppendPointer(CopyPointer, TEXT("_mod"));
		TSharedPtr<FJsonObject> Modifiers;
		if (!ReadRequiredObject(Copy, TEXT("_mod"), CopyPointer, Modifiers, State) ||
			!CheckAllowedKeys(*Modifiers, {TEXT("lairActions"), TEXT("regionalEffects"), TEXT("mythicEncounter")}, ModPointer, State))
		{
			return false;
		}

		for (const FGroupRuleField& Field : GroupRuleFields)
		{
			const auto Value = FindExactField(*Modifiers, Field.Name);
			if (!Value.IsValid()) { continue; }

			const FString FieldPointer = AppendPointer(ModPointer, Field.Name);
			auto& Blocks = Group.*Field.Member;
			if (Value->Type == EJson::Array)
			{
				const auto& Operations = Value->AsArray();
				for (int32 Index = 0; Index < Operations.Num(); ++Index)
				{
					if (!ApplyGroupRuleOperation(Operations[Index], AppendPointer(FieldPointer, FString::FromInt(Index)), Blocks, State))
					{
						return false;
					}
				}
			}
			else if (!ApplyGroupRuleOperation(Value, FieldPointer, Blocks, State))
			{
				return false;
			}
		}
		return true;
	}

	bool ResolveLegendaryGroup(const FDnd5eRecordId& Key, TMap<FDnd5eRecordId, FGroupRow>& Rows,
		FReadState& State, int32 Depth)
	{
		auto& Row = Rows.FindChecked(Key);
		if (Row.Status == EGroupState::Resolved || Row.Status == EGroupState::Unavailable) { return true; }

		const FString& Pointer = Row.Group.DefinitionOrigin.JsonPointer;
		const FString CopyPointer = AppendPointer(Pointer, TEXT("_copy"));
		State.SourceId = Row.Group.SourceId;
		if (Row.Status == EGroupState::Visiting)
		{
			return Fail(State, Codes::InvalidFieldValue, CopyPointer, TEXT("Legendary group copy cycle."));
		}
		if (Depth >= MaxLegendaryGroupCopyDepth)
		{
			return Fail(State, Codes::ResourceLimitExceeded, CopyPointer, TEXT("Legendary group copy depth exceeded."));
		}
		Row.Status = EGroupState::Visiting;

		if (const auto CopyValue = FindExactField(*Row.Object, TEXT("_copy")))
		{
			TSharedPtr<FJsonObject> Copy;
			FString Name;
			FString Source;
			if (!RequireObject(CopyValue, CopyPointer, Copy, State) ||
				!CheckAllowedKeys(*Copy, {TEXT("name"), TEXT("source"), TEXT("_mod")}, CopyPointer, State) ||
				!ReadRequiredString(*Copy, TEXT("name"), CopyPointer, Name, State) ||
				!ReadRequiredString(*Copy, TEXT("source"), CopyPointer, Source, State) ||
				!ValidateIdentityText(Name, AppendPointer(CopyPointer, TEXT("name")), State) ||
				!ValidateIdentityText(Source, AppendPointer(CopyPointer, TEXT("source")), State))
			{
				return false;
			}

			const auto ParentKey = MakeGroupKey(Key.DatasetNamespace, Name, Source);
			const auto* Parent = Rows.Find(ParentKey);
			if (!Parent)
			{
				AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::UnresolvedReference,
					CopyPointer, FString::Printf(TEXT("Legendary group parent %s|%s was not found."), *Name, *Source));
				Row.Status = EGroupState::Unavailable;
				return true;
			}
			if (!ResolveLegendaryGroup(ParentKey, Rows, State, Depth + 1)) { return false; }
			State.SourceId = Row.Group.SourceId;
			if (Parent->Status != EGroupState::Resolved)
			{
				Row.Status = EGroupState::Unavailable;
				return true;
			}

			for (const FGroupRuleField& Field : GroupRuleFields)
			{
				if (!FindExactField(*Row.Object, Field.Name).IsValid())
				{
					Row.Group.*Field.Member = Parent->Group.*Field.Member;
				}
			}
			if (!ApplyGroupRuleModifiers(*Copy, CopyPointer, Row.Group, State)) { return false; }
		}

		Row.Group.bHasDefinition = true;
		Row.Status = EGroupState::Resolved;
		return true;
	}

	bool ReadGroupDefinitions(const FDnd5eJsonDocument& Document, TMap<FDnd5eRecordId, FDnd5eCreatureLegendaryGroup>& Out,
		TArray<FDnd5eDiagnostic>& Diagnostics)
	{
		FReadState State{Document.Context, Document.JsonText, Diagnostics};
		TSharedPtr<FJsonValue> RootValue;
		TSharedPtr<FJsonObject> Root;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!ValidateReadContext(State) || !ValidateDocumentText(State) || !PreflightJson(State) ||
			!ParseJsonDocument(RootValue, State) || !RequireObject(RootValue, TEXT(""), Root, State) ||
			!ReadRequiredArray(*Root, TEXT("legendaryGroup"), TEXT(""), Values, State))
		{
			return false;
		}
		if (Values->Num() > 4096)
		{
			return Fail(State, Codes::ResourceLimitExceeded, TEXT("/legendaryGroup"), TEXT("Too many legendary groups."));
		}

		TMap<FDnd5eRecordId, FGroupRow> Rows;
		TArray<FDnd5eRecordId> Order;
		Rows.Reserve(Values->Num());
		Order.Reserve(Values->Num());
		for (int32 Index = 0; Index < Values->Num(); ++Index)
		{
			const FString Pointer = AppendPointer(TEXT("/legendaryGroup"), FString::FromInt(Index));
			FGroupRow Row;
			if (!ReadGroupRow((*Values)[Index], Pointer, Row, State)) { return false; }
			const auto Key = MakeGroupKey(Document.Context.DatasetNamespace, Row.Group.Name, Row.Group.SourceId);
			if (Rows.Contains(Key))
			{
				return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Duplicate legendary group identity."));
			}
			Order.Add(Key);
			Rows.Add(Key, MoveTemp(Row));
		}

		for (const auto& Key : Order)
		{
			if (!ResolveLegendaryGroup(Key, Rows, State, 0)) { return false; }
		}
		Out.Reserve(Order.Num());
		for (const auto& Key : Order) { Out.Add(Key, MoveTemp(Rows.FindChecked(Key).Group)); }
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
			? FString::Printf(TEXT("Legendary group %s|%s has an unavailable parent."), *Reference.Name, *Reference.SourceId)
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