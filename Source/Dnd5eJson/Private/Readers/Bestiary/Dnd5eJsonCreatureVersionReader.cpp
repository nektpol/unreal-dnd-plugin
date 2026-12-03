// Developed by Neko Creative Technologies

#include "Readers/Bestiary/Dnd5eJsonCreatureVersionReader.h"

namespace
{
	using namespace Dnd5eJsonReader;

	TSharedPtr<FJsonObject> CloneObject(const TSharedPtr<FJsonObject>& Object);

	TSharedPtr<FJsonValue> CloneValue(const TSharedPtr<FJsonValue>& Value)
	{
		if (!Value || Value->Type == EJson::Null) { return MakeShared<FJsonValueNull>(); }
		if (Value->Type == EJson::Object) { return MakeShared<FJsonValueObject>(CloneObject(Value->AsObject())); }
		if (Value->Type == EJson::Array)
		{
			TArray<TSharedPtr<FJsonValue>> Children;
			for (const auto& Child : Value->AsArray()) { Children.Add(CloneValue(Child)); }
			return MakeShared<FJsonValueArray>(MoveTemp(Children));
		}
		return Value;
	}

	TSharedPtr<FJsonObject> CloneObject(const TSharedPtr<FJsonObject>& Object)
	{
		const auto Copy = MakeShared<FJsonObject>();
		for (const auto& Pair : Object->Values) { Copy->SetField(Pair.Key, CloneValue(Pair.Value)); }
		return Copy;
	}

	bool SubstituteVariables(TSharedPtr<FJsonValue>& Value, const FJsonObject& Variables,
		const FString& Pointer, FReadState& State, int32 Depth = 0)
	{
		if (Depth > 64) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Version template is too deep.")); }
		if (!Value) { return true; }
		if (Value->Type == EJson::String)
		{
			FString Text = Value->AsString();
			int32 Start = Text.Find(TEXT("{{"));
			while (Start != INDEX_NONE)
			{
				const int32 End = Text.Find(TEXT("}}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start + 2);
				if (End == INDEX_NONE) { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Unclosed version variable.")); }
				const FString Key = Text.Mid(Start + 2, End - Start - 2);
				const auto Replacement = FindExactField(Variables, *Key);
				if (!Replacement || Replacement->Type != EJson::String)
				{
					return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Missing string version variable."));
				}
				const FString Insert = Replacement->AsString();
				if (Text.Len() + Insert.Len() > 1024 * 1024)
				{
					return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Expanded version string is too long."));
				}
				Text = Text.Left(Start) + Insert + Text.Mid(End + 2);
				Start = Text.Find(TEXT("{{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start + Insert.Len());
			}
			Value = MakeShared<FJsonValueString>(MoveTemp(Text));
		}
		else if (Value->Type == EJson::Object)
		{
			for (auto& Pair : Value->AsObject()->Values)
			{
				if (!SubstituteVariables(Pair.Value, Variables, AppendPointer(Pointer, FString(Pair.Key.Len(), *Pair.Key)), State, Depth + 1)) { return false; }
			}
		}
		else if (Value->Type == EJson::Array)
		{
			TArray<TSharedPtr<FJsonValue>> Children = Value->AsArray();
			for (int32 Index = 0; Index < Children.Num(); ++Index)
			{
				if (!SubstituteVariables(Children[Index], Variables, AppendPointer(Pointer, FString::FromInt(Index)), State, Depth + 1)) { return false; }
			}
			Value = MakeShared<FJsonValueArray>(MoveTemp(Children));
		}
		return true;
	}

	bool AddVersion(const TSharedPtr<FJsonObject>& Directive, const FDnd5eCreatureCopyRow& Parent,
		const FDnd5eCreatureCopyIndex& Index, const FString& Pointer,
		TArray<FDnd5eCreatureCopyRow>& Out, FReadState& State)
	{
		if (Out.Num() >= 4096)
		{
			return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Too many expanded creature versions."));
		}
		TSharedPtr<FJsonObject> Version = CloneObject(Directive);
		FString Name;
		FString Source;
		if (!ReadRequiredString(*Version, TEXT("name"), Pointer, Name, State) ||
			!ReadRequiredString(*Version, TEXT("source"), Pointer, Source, State)) { return false; }
		const auto Copy = MakeShared<FJsonObject>();
		Copy->SetStringField(TEXT("name"), Parent.Object->GetStringField(TEXT("name")));
		Copy->SetStringField(TEXT("source"), Parent.Object->GetStringField(TEXT("source")));
		const auto Preserve = MakeShared<FJsonObject>();
		Preserve->SetBoolField(TEXT("*"), true);
		Copy->SetObjectField(TEXT("_preserve"), Preserve);
		for (const TCHAR* Key : {TEXT("_mod"), TEXT("_templates"), TEXT("_preserve")})
		{
			if (const auto Field = FindExactField(*Version, Key)) { Copy->SetField(Key, Field); }
			Version->RemoveField(Key);
		}
		Version->SetObjectField(TEXT("_copy"), Copy);
		FDnd5eCreatureCopyIndex LocalIndex;
		LocalIndex.TemplateRows = Index.TemplateRows;
		LocalIndex.AmbiguousTemplateKeys = Index.AmbiguousTemplateKeys;
		LocalIndex.bHasTemplateDocument = Index.bHasTemplateDocument;
		TSharedPtr<FJsonObject> Base = CloneObject(Parent.Object);
		Base->RemoveField(TEXT("_versions"));
		Base->RemoveField(TEXT("hasToken"));
		Base->RemoveField(TEXT("hasFluff"));
		Base->RemoveField(TEXT("hasFluffImages"));
		for (const TCHAR* Key : {TEXT("additionalSources"), TEXT("otherSources")})
		{
			if (const auto Sources = FindExactField(*Base, Key); Sources && Sources->Type == EJson::Array)
			{
				TArray<TSharedPtr<FJsonValue>> Filtered = Sources->AsArray();
				Filtered.RemoveAll([&Source](const auto& Entry)
				{
					if (!Entry || Entry->Type != EJson::Object) { return false; }
					const auto Publication = FindExactField(*Entry->AsObject(), TEXT("source"));
					return Publication && Publication->Type == EJson::String && Publication->AsString() == Source;
				});
				Base->SetArrayField(Key, Filtered);
			}
		}
		IndexCreatureCopyRow(LocalIndex, {Base, Parent.RelativeFilePath, Parent.JsonPointer});
		TSharedPtr<FJsonObject> Assembled;
		TArray<FDnd5eCreatureCopyRow> Ancestors;
		if (!ResolveCreatureCopy(LocalIndex, {Version, Parent.RelativeFilePath, Pointer}, Assembled, Ancestors, State)) { return false; }
		Out.Add({Assembled, Parent.RelativeFilePath, Pointer});
		return true;
	}
}

bool Dnd5eJsonCreatureVersionReader::Expand(const FDnd5eCreatureCopyRow& Parent,
	const FDnd5eCreatureCopyIndex& Index, TArray<FDnd5eCreatureCopyRow>& Out, Dnd5eJsonReader::FReadState& State)
{
	using namespace Dnd5eJsonReader;
	const auto Versions = FindExactField(*Parent.Object, TEXT("_versions"));
	if (Versions && Versions->Type != EJson::Null)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		const FString Path = AppendPointer(Parent.JsonPointer, TEXT("_versions"));
		if (!RequireArray(Versions, Path, Rows, State)) { return false; }
		if (Rows->Num() > 4096) { return Fail(State, Codes::ResourceLimitExceeded, Path, TEXT("Too many creature versions.")); }
		for (int32 RowIndex = 0; RowIndex < Rows->Num(); ++RowIndex)
		{
			const FString Pointer = AppendPointer(Path, FString::FromInt(RowIndex));
			TSharedPtr<FJsonObject> Row;
			if (!RequireObject((*Rows)[RowIndex], Pointer, Row, State)) { return false; }
			const auto Abstract = FindExactField(*Row, TEXT("_abstract"));
			if (!Abstract)
			{
				if (!AddVersion(Row, Parent, Index, Pointer, Out, State)) { return false; }
				continue;
			}
			TSharedPtr<FJsonObject> Template;
			const TArray<TSharedPtr<FJsonValue>>* Implementations = nullptr;
			if (!RequireObject(Abstract, AppendPointer(Pointer, TEXT("_abstract")), Template, State) ||
				!ReadRequiredArray(*Row, TEXT("_implementations"), Pointer, Implementations, State)) { return false; }
			if (Implementations->Num() > 4096) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Too many version implementations.")); }
			for (int32 ImplIndex = 0; ImplIndex < Implementations->Num(); ++ImplIndex)
			{
				const FString ImplPointer = AppendPointer(AppendPointer(Pointer, TEXT("_implementations")), FString::FromInt(ImplIndex));
				TSharedPtr<FJsonObject> Implementation;
				TSharedPtr<FJsonObject> Expanded = CloneObject(Template);
				if (!RequireObject((*Implementations)[ImplIndex], ImplPointer, Implementation, State)) { return false; }
				if (const auto Variables = FindExactField(*Implementation, TEXT("_variables")))
				{
					TSharedPtr<FJsonObject> VariableObject;
					if (!RequireObject(Variables, AppendPointer(ImplPointer, TEXT("_variables")), VariableObject, State)) { return false; }
					TSharedPtr<FJsonValue> ExpandedValue = MakeShared<FJsonValueObject>(Expanded);
					if (!SubstituteVariables(ExpandedValue, *VariableObject, ImplPointer, State)) { return false; }
					Expanded = ExpandedValue->AsObject();
				}
				for (const auto& Pair : Implementation->Values)
				{
					if (Pair.Key != TEXT("_variables")) { Expanded->SetField(Pair.Key, Pair.Value); }
				}
				if (!AddVersion(Expanded, Parent, Index, ImplPointer, Out, State)) { return false; }
			}
		}
	}
	const auto Variants = FindExactField(*Parent.Object, TEXT("variant"));
	if (!Variants || Variants->Type != EJson::Array) { return true; }
	for (int32 VariantIndex = 0; VariantIndex < Variants->AsArray().Num(); ++VariantIndex)
	{
		const auto Value = Variants->AsArray()[VariantIndex];
		if (!Value || Value->Type != EJson::Object) { continue; }
		const auto Variant = Value->AsObject();
		const auto Version = FindExactField(*Variant, TEXT("_version"));
		if (!Version || Version->Type == EJson::Null) { continue; }
		const FString Pointer = AppendPointer(AppendPointer(AppendPointer(Parent.JsonPointer, TEXT("variant")),
			FString::FromInt(VariantIndex)), TEXT("_version"));
		TSharedPtr<FJsonObject> Description;
		if (!RequireObject(Version, Pointer, Description, State)) { return false; }
		const auto Directive = MakeShared<FJsonObject>();
		const auto Name = FindExactField(*Description, TEXT("name"));
		const auto Source = FindExactField(*Description, TEXT("source"));
		Directive->SetField(TEXT("name"), Name ? Name : FindExactField(*Variant, TEXT("name")));
		Directive->SetField(TEXT("source"), Source ? Source : FindExactField(*Variant, TEXT("source")) ?
			FindExactField(*Variant, TEXT("source")) : FindExactField(*Parent.Object, TEXT("source")));
		Directive->SetField(TEXT("variant"), MakeShared<FJsonValueNull>());
		FString Target;
		TArray<TSharedPtr<FJsonValue>> Entries;
		if (FindExactField(*Description, TEXT("addAs")))
		{
			if (!ReadRequiredString(*Description, TEXT("addAs"), Pointer, Target, State)) { return false; }
			TSharedPtr<FJsonObject> Entry = CloneObject(Variant);
			for (const TCHAR* Key : {TEXT("_version"), TEXT("type"), TEXT("source"), TEXT("page")}) { Entry->RemoveField(Key); }
			Entries.Add(MakeShared<FJsonValueObject>(Entry));
		}
		else if (FindExactField(*Description, TEXT("addHeadersAs")))
		{
			if (!ReadRequiredString(*Description, TEXT("addHeadersAs"), Pointer, Target, State)) { return false; }
			const auto Children = FindExactField(*Variant, TEXT("entries"));
			if (Children && Children->Type == EJson::Array)
			{
				for (const auto& Child : Children->AsArray())
				{
					if (!Child || Child->Type != EJson::Object ||
						!FindExactField(*Child->AsObject(), TEXT("name")) || !FindExactField(*Child->AsObject(), TEXT("entries"))) { continue; }
					TSharedPtr<FJsonObject> Entry = CloneObject(Child->AsObject());
					Entry->RemoveField(TEXT("type"));
					Entry->RemoveField(TEXT("source"));
					Entries.Add(MakeShared<FJsonValueObject>(Entry));
				}
			}
		}
		else { continue; }
		const auto Operation = MakeShared<FJsonObject>();
		Operation->SetStringField(TEXT("mode"), TEXT("appendArr"));
		Operation->SetArrayField(TEXT("items"), Entries);
		const auto Modifiers = MakeShared<FJsonObject>();
		Modifiers->SetObjectField(Target, Operation);
		Directive->SetObjectField(TEXT("_mod"), Modifiers);
		if (!AddVersion(Directive, Parent, Index, Pointer, Out, State)) { return false; }
	}
	return true;
}
