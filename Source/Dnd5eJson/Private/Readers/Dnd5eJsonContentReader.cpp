#include "Dnd5eJsonInlineSyntax.h"
#include "Readers/Dnd5eJsonSize.h"
#include "Readers/Dnd5eJsonReaderInternal.h"

#include "Dnd5eTags.h"
#include "Content/Dnd5eTablePresentation.h"
#include "Algo/AllOf.h"
#include "Classes/Dnd5eClassTypes.h"
#include "String/LexFromString.h"
#include "Algo/Find.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace Dnd5eJsonReader
{
	bool ConsumeContentBudget(const FString& Pointer, FReadState& State)
	{
		return ++State.Budget->ContentValues <= 100000 || Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Converted Content exceeds the 100000 entry/inline fragment budget."));
	}

	bool CheckContentDepth(int32 Depth, const FString& Pointer, FReadState& State)
	{
		return Depth <= 64 || Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Content/inline nesting exceeds the conversion depth limit."));
	}

	bool SerializeValue(const TSharedPtr<FJsonValue>& Value, FString& OutJson, const FString& Pointer, FReadState& State)
	{
		FString Json;
		if (Value.IsValid() && Value->Type != EJson::Object && Value->Type != EJson::Array)
		{
			// UE's writer expects a document container. Unwrap one serialized array element.
			const TArray<TSharedPtr<FJsonValue>> Wrapper{Value};
			if (!FJsonSerializer::Serialize(Wrapper, TJsonWriterFactory<>::Create(&Json)))
			{ return Fail(State, Codes::SerializationFailure, Pointer, TEXT("Could not retain a scalar JSON value.")); }
			Json.TrimStartAndEndInline(); OutJson = Json.Mid(1, Json.Len() - 2).TrimStartAndEnd(); return true;
		}
		if (!FJsonSerializer::Serialize(Value, TEXT(""), TJsonWriterFactory<>::Create(&Json)))
		{
			return Fail(State, Codes::SerializationFailure, Pointer, TEXT("Could not retain the complete unsupported JSON value."));
		}
		OutJson = MoveTemp(Json);
		return true;
	}

	template<typename T>
	FDnd5eContentBlock MakeBlock(FGameplayTag Kind, const T& Payload, const FDnd5eContentMetadata& Metadata)
	{
		FDnd5eContentBlock Block;
		Block.Kind = Kind;
		Block.Payload = FInstancedStruct::Make<T>(Payload);
		Block.Metadata = Metadata;
		return Block;
	}

	template<typename T>
	FDnd5eInlineContent MakeInline(FGameplayTag Kind, const T& Payload, const FDnd5eContentMetadata& Metadata)
	{
		FDnd5eInlineContent Inline;
		Inline.Kind = Kind;
		Inline.Payload = FInstancedStruct::Make<T>(Payload);
		Inline.Metadata = Metadata;
		return Inline;
	}

	bool HasOnlyKeys(const FJsonObject& Object, std::initializer_list<const TCHAR*> Keys)
	{
		for (const auto& Pair : Object.Values)
		{
			const FString Key(Pair.Key.Len(), *Pair.Key);
			bool bKnown = false;
			for (const TCHAR* Known : Keys) { if (Key.Equals(Known, ESearchCase::CaseSensitive)) { bKnown = true; break; } }
			if (!bKnown) { return false; }
		}
		return true;
	}

	bool ReadNodeMetadata(const FJsonObject& Object, const FString& Pointer, FDnd5eContentMetadata& Metadata, FReadState& State)
	{
		if (const auto Source = FindExactField(Object, TEXT("source")))
		{
			if (Source->Type != EJson::String || !Source->TryGetString(Metadata.SourceId)) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("source")), TEXT("Expected source text.")); }
		}
		if (const auto Page = FindExactField(Object, TEXT("page")))
		{
			if (!ReadPage(Page, AppendPointer(Pointer, TEXT("page")), Metadata.Page, State)) { return false; }
		}
		if (const auto Id = FindExactField(Object, TEXT("id")))
		{
			if (Id->Type != EJson::String || !Id->TryGetString(Metadata.AnchorId)) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("id")), TEXT("Expected an anchor identifier string.")); }
		}
		return true;
	}

	bool PreservePresentation(const FJsonObject& Object, const TCHAR* Key, FDnd5eContentMetadata& Metadata, const FString& Pointer, FReadState& State)
	{
		const auto Value = FindExactField(Object, Key); if (!Value.IsValid()) { return true; }
		TSharedPtr<FJsonObject> Evidence;
		if (!Metadata.AdditionalMetadataJson.IsEmpty())
		{
			if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Metadata.AdditionalMetadataJson), Evidence,
				FJsonSerializer::EFlags::StoreNumbersAsStrings) || !Evidence.IsValid())
			{
				return Fail(State, Codes::SerializationFailure, Pointer, TEXT("Could not merge retained presentation evidence."));
			}
		}
		else { Evidence = MakeShared<FJsonObject>(); }
		Evidence->SetField(Key, Value);
		FString Candidate;
		if (!SerializeValue(MakeShared<FJsonValueObject>(Evidence), Candidate, Pointer, State)) { return false; }
		Metadata.AdditionalMetadataJson = MoveTemp(Candidate);
		AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::PreservedUnsupportedMetadata,
			AppendPointer(Pointer, Key), TEXT("Unhandled presentation is retained with its original evidence."));
		return true;
	}

	bool UnsupportedBlock(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, FDnd5eContentBlock& OutBlock, FReadState& State)
	{
		FDnd5eUnsupportedContent Unsupported;
		Unsupported.SourceFormat = TEXT("5etools");
		Unsupported.FragmentKind = EDnd5eSourceFragmentKind::Json;
		if (!SerializeValue(Value, Unsupported.SourceFragment, Pointer, State)) { return false; }
		auto Metadata = MakeContentMetadata(Pointer, State);
		if (Value->Type == EJson::Object)
		{
			const auto Object = Value->AsObject();
			if (const auto Type = FindExactField(*Object, TEXT("type")))
			{
				if (Type->Type == EJson::String) { Type->TryGetString(Metadata.SourceType); }
			}
			if (!ReadNodeMetadata(*Object, Pointer, Metadata, State)) { return false; }
		}
		OutBlock = MakeBlock(Dnd5e::Content::Block::Unsupported, Unsupported, Metadata);
		AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::PreservedUnsupportedContent, Pointer, TEXT("The complete unmodeled Content object is retained as JSON."));
		return true;
	}

	void UnsupportedInline(const FString& Token, const FString& Pointer, TArray<FDnd5eInlineContent>& Inlines, FReadState& State)
	{
		FDnd5eUnsupportedContent Unsupported;
		Unsupported.SourceFormat = TEXT("5etools");
		Unsupported.FragmentKind = EDnd5eSourceFragmentKind::Text;
		Unsupported.SourceFragment = Token;
		Inlines.Add(MakeInline(Dnd5e::Content::Inline::Unsupported, Unsupported, MakeContentMetadata(Pointer, State)));
		AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::PreservedUnsupportedContent, Pointer, TEXT("The complete unmodeled inline token is retained as text."));
	}

	static FString FormatAttackInlineLabel(const FString& Tag, const FString& Body)
	{
		static const TMap<FString, FString> Prefixes = {
			{TEXT("m"), TEXT("Melee")},
			{TEXT("g"), TEXT("Magical")},
			{TEXT("a"), TEXT("Area")},
			{TEXT("aw"), TEXT("Area Weapon")},
			{TEXT("r"), TEXT("Ranged")},
			{TEXT("m,r"), TEXT("Melee or Ranged")},
			{TEXT("mw"), TEXT("Melee Weapon")},
			{TEXT("rw"), TEXT("Ranged Weapon")},
			{TEXT("mw,rw"), TEXT("Melee or Ranged Weapon")},
			{TEXT("ms"), TEXT("Melee Spell")},
			{TEXT("rs"), TEXT("Ranged Spell")},
			{TEXT("ms,rs"), TEXT("Melee or Ranged Spell")}
		};

		TArray<FString> Parts;
		Body.ParseIntoArray(Parts, TEXT(","), false);
		for (FString& Part : Parts)
		{
			Part = Part.TrimStartAndEnd().ToLower();
			if (Part.IsEmpty()) { return {}; }
		}
		const FString* Prefix = Prefixes.Find(FString::Join(Parts, TEXT(",")));
		if (!Prefix) { return {}; }
		return *Prefix + (Tag.Equals(TEXT("atkr"), ESearchCase::CaseSensitive)
			? TEXT(" Attack Roll:") : TEXT(" Attack:"));
	}

	static FString FormatCombatInlineLabel(const FString& Tag, const FString& Body)
	{
		if (Tag.Equals(TEXT("atk"), ESearchCase::CaseSensitive) ||
			Tag.Equals(TEXT("atkr"), ESearchCase::CaseSensitive))
		{
			return FormatAttackInlineLabel(Tag, Body);
		}

		const FString Value = Body.TrimStartAndEnd();
		if (Tag.Equals(TEXT("actSave"), ESearchCase::CaseSensitive))
		{
			static const TMap<FString, FString> Abilities = {
				{TEXT("str"), TEXT("Strength")}, {TEXT("dex"), TEXT("Dexterity")},
				{TEXT("con"), TEXT("Constitution")}, {TEXT("int"), TEXT("Intelligence")},
				{TEXT("wis"), TEXT("Wisdom")}, {TEXT("cha"), TEXT("Charisma")}
			};
			const FString* Ability = Abilities.Find(Value.ToLower());
			return Ability ? *Ability + TEXT(" Saving Throw:") : FString();
		}
		if (Tag.Equals(TEXT("actSaveFail"), ESearchCase::CaseSensitive))
		{
			if (Value.IsEmpty()) { return TEXT("Failure:"); }
			if (Value == TEXT("1")) { return TEXT("First Failure:"); }
			if (Value == TEXT("2")) { return TEXT("Second Failure:"); }
			if (Value == TEXT("3")) { return TEXT("Third Failure:"); }
			return {};
		}
		if (Tag.Equals(TEXT("actSaveFailBy"), ESearchCase::CaseSensitive))
		{
			if (Value.IsEmpty() || Value.Len() > 9) { return {}; }
			for (TCHAR Character : Value)
			{
				if (Character < TEXT('0') || Character > TEXT('9')) { return {}; }
			}
			return TEXT("Failure by ") + Value + TEXT(" or More:");
		}
		if (Tag.Equals(TEXT("actResponse"), ESearchCase::CaseSensitive))
		{
			if (Value.IsEmpty()) { return TEXT("Response:"); }
			if (Value.Equals(TEXT("d"), ESearchCase::CaseSensitive)) { return TEXT("Response\u2014"); }
			return {};
		}
		if (!Value.IsEmpty()) { return {}; }
		if (Tag.Equals(TEXT("h"), ESearchCase::CaseSensitive)) { return TEXT("Hit: "); }
		if (Tag.Equals(TEXT("m"), ESearchCase::CaseSensitive)) { return TEXT("Miss: "); }
		if (Tag.Equals(TEXT("hom"), ESearchCase::CaseSensitive)) { return TEXT("Hit or Miss: "); }
		if (Tag.Equals(TEXT("actSaveSuccess"), ESearchCase::CaseSensitive)) { return TEXT("Success:"); }
		if (Tag.Equals(TEXT("actSaveSuccessOrFail"), ESearchCase::CaseSensitive)) { return TEXT("Failure or Success:"); }
		if (Tag.Equals(TEXT("actTrigger"), ESearchCase::CaseSensitive)) { return TEXT("Trigger:"); }
		return {};
	}

	static bool IsBareLinkHost(const FString& Host)
	{
		if (Host.Len() > 253 || !Host.Contains(TEXT("."))) { return false; }
		TArray<FString> Labels;
		Host.ParseIntoArray(Labels, TEXT("."), false);
		for (const FString& Label : Labels)
		{
			if (Label.IsEmpty() || Label.Len() > 63 || Label.StartsWith(TEXT("-")) || Label.EndsWith(TEXT("-"))) { return false; }
			for (TCHAR C : Label) { if (!FChar::IsAlnum(C) && C != TEXT('-')) { return false; } }
		}
		return Labels.Num() >= 2 && FChar::IsAlpha(Labels.Last()[0]);
	}


	static FGameplayTag SimpleStyle(const FString& Tag)
	{
		using namespace Dnd5e::Content::Formatting;
		if (Tag == TEXT("u") || Tag == TEXT("underline") || Tag == TEXT("u2") || Tag == TEXT("underlineDouble")) { return Underline; }
		if (Tag == TEXT("s") || Tag == TEXT("strike") || Tag == TEXT("s2") || Tag == TEXT("strikeDouble")) { return Strikethrough; }
		if (Tag == TEXT("code") || Tag == TEXT("kbd")) { return Monospace; }
		if (Tag == TEXT("sup")) { return Superscript; }
		if (Tag == TEXT("sub")) { return Subscript; }
		if (Tag == TEXT("highlight")) { return Highlight; }
		if (Tag == TEXT("comicNote")) { return Note; }
		if (Tag == TEXT("comic") || Tag == TEXT("comicH1") || Tag == TEXT("comicH2") ||
			Tag == TEXT("comicH3") || Tag == TEXT("comicH4")) { return DisplayFont; }
		return {};
	}

	static bool TryReadNamedStyles(const FString& Text, FGameplayTagContainer& Out)
	{
		using namespace Dnd5e::Content::Formatting;
		TArray<FString> Names;
		Text.ParseIntoArray(Names, TEXT(";"), false);
		for (FString& Name : Names)
		{
			Name.TrimStartAndEndInline();
			if (Name == TEXT("small-caps")) { Out.AddTag(SmallCaps); }
			else if (Name == TEXT("dnd-font")) { Out.AddTag(DisplayFont); }
			else if (Name == TEXT("large")) { Out.AddTag(Large); }
			else if (Name == TEXT("small")) { Out.AddTag(Small); }
			else if (Name == TEXT("capitalize")) { Out.AddTag(Capitalize); }
			else { return false; }
		}
		return !Out.IsEmpty();
	}

	static bool IsInlineColor(const FString& Color)
	{
		if (Color.StartsWith(TEXT("--")))
		{
			return Color.Len() > 2 && Color.Len() <= 128 && Algo::AllOf(Color.Mid(2),
				[](TCHAR Character) { return FChar::IsAlnum(Character) || Character == TEXT('-') || Character == TEXT('_'); });
		}
		const FString Hex = Color.StartsWith(TEXT("#")) ? Color.Mid(1) : Color;
		return Hex.Len() == 6 && Algo::AllOf(Hex, [](TCHAR Character) { return FChar::IsHexDigit(Character); });
	}

	bool ReadInlineToken(const FString& Token, const FString& Pointer, TArray<FDnd5eInlineContent>& Inlines, FReadState& State, int32 Depth)
	{
		int32 BodyStart = 2;
		while (BodyStart < Token.Len() - 1 && !FChar::IsWhitespace(Token[BodyStart])) { ++BodyStart; }
		const FString Tag = Token.Mid(2, BodyStart - 2);
		if (BodyStart < Token.Len() - 1 && FChar::IsWhitespace(Token[BodyStart])) { ++BodyStart; }
		const FString Body = Token.Mid(BodyStart, Token.Len() - BodyStart - 1);
		const auto Parts = SplitInlineArguments(Body);
		const auto Metadata = MakeContentMetadata(Pointer, State);

		const FString CombatLabel = FormatCombatInlineLabel(Tag, Body);
		if (!CombatLabel.IsEmpty())
		{
			FDnd5eFormattedContent Formatted;
			Formatted.SourceFormat = TEXT("5etools");
			Formatted.SourceReference = Token;
			Formatted.Formatting.AddTag(Dnd5e::Content::Formatting::Italic);
			if (!ReadInlines(CombatLabel, Pointer, Formatted.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Formatted, Metadata));
			return true;
		}
		if (Tag.Equals(TEXT("b"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("bold"), ESearchCase::CaseSensitive) ||
			Tag.Equals(TEXT("i"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("italic"), ESearchCase::CaseSensitive) ||
			Tag.Equals(TEXT("note"), ESearchCase::CaseSensitive))
		{
			FDnd5eFormattedContent Formatted;
			Formatted.SourceFormat = TEXT("5etools"); Formatted.SourceReference = Token;
			if (Tag.Equals(TEXT("note"), ESearchCase::CaseSensitive))
			{
				Formatted.Formatting.AddTag(Dnd5e::Content::Formatting::Note);
				Formatted.Formatting.AddTag(Dnd5e::Content::Formatting::Italic);
			}
			else { Formatted.Formatting.AddTag(Tag.Equals(TEXT("b"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("bold"), ESearchCase::CaseSensitive) ? Dnd5e::Content::Formatting::Bold : Dnd5e::Content::Formatting::Italic); }
			if (!ReadInlines(Body, Pointer, Formatted.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Formatted, Metadata));
		}
		else if (Tag == TEXT("area"))
		{
			FString Label;
			FDnd5eAnchorLinkContent Link;
			if (!TryReadAreaDestination(Parts, Label, Link.TargetAnchorId))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			Link.SourceFormat = TEXT("5etools");
			Link.SourceReference = Token;
			if (!ReadInlines(Label, Pointer, Link.Display, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::AnchorLink, Link, Metadata));
		}
		else if (const FGameplayTag Style = SimpleStyle(Tag); Style.IsValid())
		{
			FDnd5eFormattedContent Run;
			Run.SourceFormat = TEXT("5etools");
			Run.SourceReference = Token;
			Run.Formatting.AddTag(Style);
			const FString& Text = Tag == TEXT("highlight") ? Parts[0] : Body;
			if (Tag == TEXT("code"))
			{
				FDnd5eTextContent Literal;
				Literal.Text = Text;
				Literal.Text.ReplaceInline(TEXT("&quot;"), TEXT("\""), ESearchCase::CaseSensitive);
				Literal.Text.ReplaceInline(TEXT("&#39;"), TEXT("'"), ESearchCase::CaseSensitive);
				Literal.Text.ReplaceInline(TEXT("&lt;"), TEXT("<"), ESearchCase::CaseSensitive);
				Literal.Text.ReplaceInline(TEXT("&gt;"), TEXT(">"), ESearchCase::CaseSensitive);
				Literal.Text.ReplaceInline(TEXT("&amp;"), TEXT("&"), ESearchCase::CaseSensitive);
				Run.Inlines.Add(MakeInline(Dnd5e::Content::Inline::Text, Literal, Metadata));
			}
			else if (!ReadInlines(Text, Pointer, Run.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Run, Metadata));
		}
		else if (Tag == TEXT("font") && Parts.Num() == 2 && IsValidIdentityText(Parts[1]))
		{
			FDnd5eFormattedContent Run;
			Run.SourceFormat = TEXT("5etools");
			Run.SourceReference = Token;
			Run.Formatting.AddTag(Dnd5e::Content::Formatting::DisplayFont);
			if (!ReadInlines(Parts[0], Pointer, Run.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Run, Metadata));
		}
		else if (Tag == TEXT("unit"))
		{
			double Amount = 0.0;
			const bool bPlural = LexTryParseString(Amount, *Parts[0]) && Amount > 1.0;
			if (Parts.Num() < 2 || Parts.Num() > 3 || Parts[1].IsEmpty() ||
				(bPlural && (Parts.Num() != 3 || Parts[2].IsEmpty())))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			FDnd5eFormattedContent Unit;
			Unit.SourceFormat = TEXT("5etools");
			Unit.SourceReference = Token;
			if (!ReadInlines(Parts[bPlural ? 2 : 1], Pointer, Unit.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Unit, Metadata));
		}
		else if (Tag.Equals(TEXT("footnote"), ESearchCase::CaseSensitive) && Parts.Num() >= 2 && Parts.Num() <= 3 &&
			!Parts[0].IsEmpty() && !Parts[1].IsEmpty())
		{
			FDnd5eFormattedContent Footnote;
			Footnote.SourceFormat = TEXT("5etools");
			Footnote.SourceReference = Token;
			Footnote.Formatting.AddTag(Dnd5e::Content::Formatting::Note);
			const FString Title = Parts.Num() == 3 && !Parts[2].IsEmpty() ? Parts[2] + TEXT(": ") : FString();
			if (!ReadInlines(Parts[0] + TEXT(" (") + Title + Parts[1] + TEXT(")"),
				Pointer, Footnote.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Footnote, Metadata));
		}
		else if (Parts.Num() == 2 && (Tag == TEXT("style") || Tag == TEXT("color")))
		{
			FDnd5eFormattedContent Styled;
			Styled.SourceFormat = TEXT("5etools");
			Styled.SourceReference = Token;
			if (Tag == TEXT("color") && IsInlineColor(Parts[1]))
			{
				Styled.Formatting.AddTag(Dnd5e::Content::Formatting::Color);
			}
			else if (Tag != TEXT("style") || !TryReadNamedStyles(Parts[1], Styled.Formatting))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			if (!ReadInlines(Parts[0], Pointer, Styled.Inlines, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Formatted, Styled, Metadata));
		}
		else if ((Tag.Equals(TEXT("dice"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("autodice"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("damage"), ESearchCase::CaseSensitive)) && !Parts[0].IsEmpty())
		{
			FDnd5eAnnotationContent Annotation;
			Annotation.Kind = Tag == TEXT("damage") ? Dnd5e::Content::Annotation::DamageRoll : Dnd5e::Content::Annotation::DiceRoll;
			FDnd5eDiceExpression Dice;
			Dice.Expression = Parts[0];
			Dice.Syntax = TEXT("5etools");
			Annotation.Value = FInstancedStruct::Make<FDnd5eDiceExpression>(Dice);
			Annotation.SourceFormat = TEXT("5etools");
			Annotation.SourceAnnotation = Token;
			if (!ReadInlines(Parts.Num() > 1 && !Parts[1].IsEmpty() ? Parts[1] : Parts[0], Pointer, Annotation.Display, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Annotation, Annotation, Metadata));
		}
		else if (IsRecordReferenceTag(Tag))
		{
			if (!ReadRecordReference(Tag, Parts, Token, Pointer, Inlines, State, Depth)) { return false; }
		}
		else if (Tag.Equals(TEXT("link"), ESearchCase::CaseSensitive) && (Parts.Num() == 1 || Parts.Num() == 2))
		{
			FDnd5eExternalLinkContent Link;
			Link.Url = Parts.Last();
			if (!Link.Url.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase) && !Link.Url.StartsWith(TEXT("http://"), ESearchCase::IgnoreCase))
			{
				// A single bare hostname doubles as the display label. Keep the source format's default scheme.
				if (Parts.Num() != 1 || !IsBareLinkHost(Link.Url))
				{
					UnsupportedInline(Token, Pointer, Inlines, State);
					return true;
				}
				Link.Url = TEXT("http://") + Link.Url;
			}
			Link.SourceFormat = TEXT("5etools");
			Link.SourceReference = Token;
			if (!ReadInlines(Parts[0], Pointer, Link.Display, State, Depth + 1)) { return false; }
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::ExternalLink, Link, Metadata));
		}
		else
		{
			bool Handled = false;
			if (!ReadDestination(Tag, Parts, Token, Pointer, Inlines, State, Depth, Handled)) { return false; }
			if (!Handled)
			{
				if (!ReadAdditionalAnnotation(Tag, Parts, Token, Pointer, Inlines, State, Depth, Handled)) { return false; }
				if (!Handled) { UnsupportedInline(Token, Pointer, Inlines, State); }
			}
		}
		return true;
	}

	bool ReadInlines(const FString& Text, const FString& Pointer, TArray<FDnd5eInlineContent>& OutInlines, FReadState& State, int32 Depth)
	{
		if (!CheckContentDepth(Depth, Pointer, State)) { return false; }
		TArray<FDnd5eInlineContent> Inlines;
		int32 Position = 0;
		while (Position < Text.Len())
		{
			const int32 Start = Text.Find(TEXT("{@"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Position);
			const int32 EndText = Start == INDEX_NONE ? Text.Len() : Start;
			if (EndText > Position)
			{
				if (!ConsumeContentBudget(Pointer, State)) { return false; }
				FDnd5eTextContent Plain;
				Plain.Text = Text.Mid(Position, EndText - Position);
				Inlines.Add(MakeInline(Dnd5e::Content::Inline::Text, Plain, MakeContentMetadata(Pointer, State)));
			}
			if (Start == INDEX_NONE) { break; }
			if (!ConsumeContentBudget(Pointer, State)) { return false; }
			int32 Nesting = 1, End = Start + 2;
			for (; End < Text.Len(); ++End)
			{
				if (Text[End] == TEXT('{')) { if (++Nesting + Depth > 64) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Inline token depth exceeded.")); } }
				else if (Text[End] == TEXT('}') && --Nesting == 0) { break; }
			}
			if (End >= Text.Len()) { UnsupportedInline(Text.Mid(Start), Pointer, Inlines, State); break; }
			if (!ReadInlineToken(Text.Mid(Start, End - Start + 1), Pointer, Inlines, State, Depth)) { return false; }
			Position = End + 1;
		}
		if (Text.IsEmpty())
		{
			if (!ConsumeContentBudget(Pointer, State)) { return false; }
			FDnd5eTextContent Empty;
			Inlines.Add(MakeInline(Dnd5e::Content::Inline::Text, Empty, MakeContentMetadata(Pointer, State)));
		}
		OutInlines = MoveTemp(Inlines);
		return true;
	}

	bool ReadBlocks(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, TArray<FDnd5eContentBlock>& OutBlocks, FReadState& State, int32 Depth)
	{
		if (!CheckContentDepth(Depth, Pointer, State)) { return false; }
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!RequireArray(Value, Pointer, Values, State)) { return false; }
		TArray<FDnd5eContentBlock> Blocks;
		for (int32 Index = 0; Index < Values->Num(); ++Index)
		{
			FDnd5eContentBlock Block;
			if (!ReadContent((*Values)[Index], AppendPointer(Pointer, FString::FromInt(Index)), Block, State, Depth + 1)) { return false; }
			Blocks.Add(MoveTemp(Block));
		}
		OutBlocks = MoveTemp(Blocks);
		return true;
	}

	static bool ReadImageBlocks(const TSharedPtr<FJsonValue>& Value, const FString& Pointer,
		TArray<FDnd5eContentBlock>& OutImages, FReadState& State, int32 ChildDepth)
	{
		const TArray<TSharedPtr<FJsonValue>>* Images = nullptr;
		if (!RequireArray(Value, Pointer, Images, State)) { return false; }
		TArray<FDnd5eContentBlock> Candidate;
		Candidate.Reserve(Images->Num());
		for (int32 Index = 0; Index < Images->Num(); ++Index)
		{
			FDnd5eContentBlock Image;
			const FString ImagePointer = AppendPointer(Pointer, FString::FromInt(Index));
			if (!ReadContent((*Images)[Index], ImagePointer, Image, State, ChildDepth)) { return false; }
			if (Image.Kind != Dnd5e::Content::Block::Image && Image.Kind != Dnd5e::Content::Block::Unsupported)
			{
				return Fail(State, Codes::InvalidFieldValue, ImagePointer, TEXT("Supplement images need image or preserved unsupported payloads."));
			}
			Candidate.Add(MoveTemp(Image));
		}
		OutImages = MoveTemp(Candidate);
		return true;
	}

	bool ReadSupplementaryImages(const TSharedPtr<FJsonValue>& Value, const FString& Pointer,
		TArray<FDnd5eContentBlock>& OutImages, FReadState& State)
	{
		return ReadImageBlocks(Value, Pointer, OutImages, State, 0);
	}

	bool ReadInlineField(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer, TArray<FDnd5eInlineContent>& OutInlines, FReadState& State, int32 Depth)
	{
		if (!FindExactField(Object, Key).IsValid()) { return true; }
		FString Text;
		return ReadRequiredString(Object, Key, Pointer, Text, State) && ReadInlines(Text, AppendPointer(Pointer, Key), OutInlines, State, Depth + 1);
	}

	bool ReadBlockField(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer, TArray<FDnd5eContentBlock>& OutBlocks, FReadState& State, int32 Depth)
	{
		const auto Value = FindExactField(Object, Key);
		return !Value.IsValid() || ReadBlocks(Value, AppendPointer(Pointer, Key), OutBlocks, State, Depth + 1);
	}

	bool ReadImage(const FJsonObject& Object, const FString& Pointer, FDnd5eContentBlock& OutBlock,
		const FDnd5eContentMetadata& Metadata, FReadState& State, int32 Depth)
	{
		auto Unsupported = [&]() { return UnsupportedBlock(MakeShared<FJsonValueObject>(MakeShared<FJsonObject>(Object)), Pointer, OutBlock, State); };
		if (!HasOnlyKeys(Object, {TEXT("type"), TEXT("href"), TEXT("width"), TEXT("height"), TEXT("title"), TEXT("credit"), TEXT("source"), TEXT("page"), TEXT("id"), TEXT("expectsLightBackground"), TEXT("expectsDarkBackground"), TEXT("altText"), TEXT("imageType"), TEXT("grid"), TEXT("mapParent")})) { return Unsupported(); }
		FDnd5eImageContent Image; TSharedPtr<FJsonObject> Href; FString Type;
		if (!ReadRequiredObject(Object, TEXT("href"), Pointer, Href, State) || !ReadRequiredString(*Href, TEXT("type"), AppendPointer(Pointer, TEXT("href")), Type, State)) { return false; }
		if (Type.Equals(TEXT("internal"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Href, {TEXT("type"), TEXT("path")})) { return Unsupported(); }
			if (!ReadRequiredString(*Href, TEXT("path"), AppendPointer(Pointer, TEXT("href")), Image.Resource.RelativePath, State)) { return false; }
			if (!Dnd5eMedia::IsDatasetRelativePath(Image.Resource.RelativePath)) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("href")), TEXT("Image resource needs a safe dataset-relative path.")); }
			Image.Resource.Kind = EDnd5eMediaReferenceKind::DatasetRelative;
		}
		else if (Type.Equals(TEXT("external"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Href, {TEXT("type"), TEXT("url")})) { return Unsupported(); }
			if (!ReadRequiredString(*Href, TEXT("url"), AppendPointer(Pointer, TEXT("href")), Image.Resource.Url, State)) { return false; }
			if (!Image.Resource.Url.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase) && !Image.Resource.Url.StartsWith(TEXT("http://"), ESearchCase::IgnoreCase)) { return Unsupported(); }
			Image.Resource.Kind = EDnd5eMediaReferenceKind::ExternalUrl;
		}
		else { return Unsupported(); }
		FString Literal;
		if (FindExactField(Object, TEXT("imageType")))
		{
			FString Role;
			if (!ReadRequiredString(Object,TEXT("imageType"),Pointer,Role,State)) { return false; }
			if (Role==TEXT("map")) { Image.Classification.AddTag(Dnd5e::Content::ImageRole::Map); }
			else if (Role==TEXT("mapPlayer")) { Image.Classification.AddTag(Dnd5e::Content::ImageRole::PlayerMap); }
			else { return Unsupported(); }
		}
		if (const auto Parent=FindExactField(Object,TEXT("mapParent")))
		{
			const auto At=AppendPointer(Pointer,TEXT("mapParent"));TSharedPtr<FJsonObject> Source;
			if (!RequireObject(Parent,At,Source,State)) { return false; }
			if (!HasOnlyKeys(*Source,{TEXT("id")})||!Image.Classification.HasTagExact(Dnd5e::Content::ImageRole::PlayerMap)) { return Unsupported(); }
			if (!ReadRequiredString(*Source,TEXT("id"),At,Image.ParentAnchorId,State)) { return false; }
			if (Image.ParentAnchorId.TrimStartAndEnd().IsEmpty()) { return Fail(State,Codes::InvalidFieldValue,AppendPointer(At,TEXT("id")),TEXT("Empty map parent.")); }
		}
		if (const auto V=FindExactField(Object,TEXT("grid")))
		{
			const auto At=AppendPointer(Pointer,TEXT("grid"));TSharedPtr<FJsonObject> Grid;FString Shape;
			if (!RequireObject(V,At,Grid,State)||!ReadRequiredString(*Grid,TEXT("type"),At,Shape,State)) { return false; }
			if (Shape!=TEXT("square")||!HasOnlyKeys(*Grid,{TEXT("type"),TEXT("size"),TEXT("offsetX"),TEXT("offsetY"),TEXT("scale")})) { return Unsupported(); }
			auto& G=Image.Grid;
			if (!ReadRequiredInteger(*Grid,TEXT("size"),At,1,MAX_int32,G.Size,Literal,State)) { return false; }
			if (FindExactField(*Grid,TEXT("scale"))&&!ReadRequiredInteger(*Grid,TEXT("scale"),At,1,MAX_int32,G.Scale,Literal,State)) { return false; }
			const auto Offset=[&](const TCHAR* Key,bool& Has,int32& Out)
			{
				const auto Field=FindExactField(*Grid,Key);if (!Field) { return true; }
				FDnd5eNumber N;const FString Location=AppendPointer(At,Key);
				if (!ReadNumberValue(Field,Location,N,State)) { return false; }
				if (N.Kind!=EDnd5eNumberKind::Integer) { return Fail(State,Codes::InvalidFieldValue,Location,TEXT("Expected a signed grid offset.")); }
				Has=true;Out=N.Integer;return true;
			};
			if (!Offset(TEXT("offsetX"),G.bHasOffsetX,G.OffsetX)||!Offset(TEXT("offsetY"),G.bHasOffsetY,G.OffsetY)) { return false; }
		}
		if (FindExactField(Object, TEXT("width")))
		{
			if (!ReadRequiredInteger(Object, TEXT("width"), Pointer, 1, MAX_int32, Image.Width, Literal, State)) { return false; } Image.bHasWidth = true;
		}
		if (FindExactField(Object, TEXT("height")))
		{
			if (!ReadRequiredInteger(Object, TEXT("height"), Pointer, 1, MAX_int32, Image.Height, Literal, State)) { return false; } Image.bHasHeight = true;
		}
		if (!ReadInlineField(Object, TEXT("title"), Pointer, Image.Title, State, Depth) || !ReadInlineField(Object, TEXT("credit"), Pointer, Image.Credit, State, Depth)) { return false; }
		if (const auto Alt = FindExactField(Object, TEXT("altText")))
		{
			if (Alt->Type != EJson::String) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("altText")), TEXT("Expected image alternative text.")); }
			Image.AltText = Alt->AsString();
		}
		bool bLight = false;
		bool bDark = false;
		if (!ReadOptionalBool(Object, TEXT("expectsLightBackground"), Pointer, bLight, State) ||
			!ReadOptionalBool(Object, TEXT("expectsDarkBackground"), Pointer, bDark, State)) { return false; }
		if (bLight) { Image.Presentation.AddTag(Dnd5e::Content::Presentation::ExpectsLightBackground); }
		if (bDark) { Image.Presentation.AddTag(Dnd5e::Content::Presentation::ExpectsDarkBackground); }
		OutBlock = MakeBlock(Dnd5e::Content::Block::Image, Image, Metadata); return true;
	}

	bool ReadRollInteger(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer, int32& OutInteger, FReadState& State)
	{
		TSharedPtr<FJsonValue> Value;
		FDnd5eNumber Number;
		if (!ReadRequiredValue(Object, Key, EJson::Number, Pointer, Value, State) || !ReadNumberValue(Value, AppendPointer(Pointer, Key), Number, State)) { return false; }
		if (Number.Kind != EDnd5eNumberKind::Integer) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, Key), TEXT("Expected a finite int32 roll/display integer.")); }
		OutInteger = Number.Integer;
		return true;
	}

	bool ReadRollBound(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer, bool bMinimum, FDnd5eTableRollRange& Range, FReadState& State)
	{
		TSharedPtr<FJsonValue> Value;
		FDnd5eNumber Number;
		if (!ReadRequiredValue(Object, Key, EJson::Number, Pointer, Value, State) || !ReadNumberValue(Value, AppendPointer(Pointer, Key), Number, State)) { return false; }
		const FString Expected = bMinimum ? TEXT("-100000000000000000000") : TEXT("100000000000000000000");
		const FString Exponent = bMinimum ? TEXT("-1e20") : TEXT("1e20");
		const FString SignedExponent = bMinimum ? TEXT("-1e+20") : TEXT("1e+20");
		if (Number.SourceLiteral.Equals(Expected, ESearchCase::CaseSensitive) || Number.SourceLiteral.Equals(Exponent, ESearchCase::IgnoreCase) || Number.SourceLiteral.Equals(SignedExponent, ESearchCase::IgnoreCase))
		{
			if (bMinimum) { Range.bMinimumUnbounded = true; }
			else { Range.bMaximumUnbounded = true; }
			return true;
		}
		if (Number.Kind != EDnd5eNumberKind::Integer) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, Key), TEXT("Roll bound is neither int32 nor a recognized source infinity sentinel.")); }
		const int32 Bound = Number.Integer == 0 ? 100 : Number.Integer;
		if (bMinimum)
		{
			Range.Minimum = Bound;
			if (Number.Integer == 0) { Range.bHasDisplayMinimum = true; Range.DisplayMinimum = 0; }
		}
		else
		{
			Range.Maximum = Bound;
			if (Number.Integer == 0) { Range.bHasDisplayMaximum = true; Range.DisplayMaximum = 0; }
		}
		return true;
	}

	bool ReadTableCell(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, FDnd5eTableCellContent& OutCell, FReadState& State, int32 Depth)
	{
		FDnd5eTableCellContent Cell;
		const auto Object = Value->Type == EJson::Object ? Value->AsObject() : nullptr;
		const auto TypeValue = Object ? FindExactField(*Object, TEXT("type")) : nullptr;
		FString ContentType;
		const bool bSection = TypeValue && TypeValue->TryGetString(ContentType) &&
			(ContentType.Equals(TEXT("entries"), ESearchCase::CaseSensitive) ||
			 ContentType.Equals(TEXT("section"), ESearchCase::CaseSensitive));
		if (!Object || bSection || ContentType.Equals(TEXT("image"), ESearchCase::CaseSensitive) || ContentType.Equals(TEXT("table"), ESearchCase::CaseSensitive) || ContentType.Equals(TEXT("bonus"), ESearchCase::CaseSensitive) || ContentType.Equals(TEXT("bonusSpeed"), ESearchCase::CaseSensitive) || ContentType.Equals(TEXT("dice"), ESearchCase::CaseSensitive))
		{
			FDnd5eContentBlock Block;
			if (!ReadContent(Value, Pointer, Block, State, Depth + 1)) { return false; }
			Cell.Blocks.Add(MoveTemp(Block));
		}
		else
		{
			if (!CheckAllowedKeys(*Object, {TEXT("type"), TEXT("roll"), TEXT("entry"), TEXT("width"), TEXT("style")}, Pointer, State)) { return false; }
			FString Type;
			if (!ReadRequiredString(*Object, TEXT("type"), Pointer, Type, State)) { return false; }
			if (!Type.Equals(TEXT("cell"), ESearchCase::CaseSensitive) && !Type.Equals(TEXT("cellHeader"), ESearchCase::CaseSensitive)) { return Fail(State, Codes::UnsupportedRequiredValue, Pointer, TEXT("Unknown table-cell form.")); }
			if (const auto Style = FindExactField(*Object, TEXT("style")))
			{
				FString Class;
				if (Type != TEXT("cellHeader") || !Style->TryGetString(Class) || Class != TEXT("th-skewer"))
				{ return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("style")), TEXT("Unknown table header style.")); }
				Cell.Presentation.AddTag(Dnd5e::Content::Presentation::SkewHeader);
			}
			if (FindExactField(*Object, TEXT("width")).IsValid())
			{
				FString Literal;
				if (!ReadRequiredInteger(*Object, TEXT("width"), Pointer, 1, MAX_int32, Cell.ColumnSpan, Literal, State)) { return false; }
			}
			if (const auto Entry = FindExactField(*Object, TEXT("entry")))
			{
				FDnd5eContentBlock Block;
				if (!ReadContent(Entry, AppendPointer(Pointer, TEXT("entry")), Block, State, Depth + 1)) { return false; }
				Cell.Blocks.Add(MoveTemp(Block));
			}
			if (const auto RollValue = FindExactField(*Object, TEXT("roll")))
			{
				TSharedPtr<FJsonObject> Roll;
				const FString RollPointer = AppendPointer(Pointer, TEXT("roll"));
				if (!RequireObject(RollValue, RollPointer, Roll, State) || !CheckAllowedKeys(*Roll, {TEXT("exact"), TEXT("min"), TEXT("max"), TEXT("pad"), TEXT("displayMin"), TEXT("displayMax")}, RollPointer, State)) { return false; }
				Cell.bHasRollRange = true;
				FString Literal;
				if (FindExactField(*Roll, TEXT("exact")).IsValid())
				{
					if (FindExactField(*Roll, TEXT("min")).IsValid() || FindExactField(*Roll, TEXT("max")).IsValid()) { return Fail(State, Codes::InvalidFieldValue, RollPointer, TEXT("Use exact or min/max, not both.")); }
					if (!ReadRollBound(*Roll, TEXT("exact"), RollPointer, true, Cell.RollRange, State)) { return false; }
					if (Cell.RollRange.bMinimumUnbounded) { return Fail(State, Codes::InvalidFieldValue, RollPointer, TEXT("An exact roll needs a finite value.")); }
					Cell.RollRange.Maximum = Cell.RollRange.Minimum;
					Cell.RollRange.bHasDisplayMaximum = Cell.RollRange.bHasDisplayMinimum;
					Cell.RollRange.DisplayMaximum = Cell.RollRange.DisplayMinimum;
				}
				else
				{
					if (!ReadRollBound(*Roll, TEXT("min"), RollPointer, true, Cell.RollRange, State) || !ReadRollBound(*Roll, TEXT("max"), RollPointer, false, Cell.RollRange, State)) { return false; }
					if (!Cell.RollRange.bMinimumUnbounded && !Cell.RollRange.bMaximumUnbounded && Cell.RollRange.Maximum < Cell.RollRange.Minimum) { return Fail(State, Codes::InvalidFieldValue, RollPointer, TEXT("Roll range is reversed.")); }
				}
				bool bPad = false;
				if (!ReadOptionalBool(*Roll, TEXT("pad"), RollPointer, bPad, State)) { return false; }
				Cell.RollRange.PadToDigits = bPad ? 2 : 0;
				if (FindExactField(*Roll, TEXT("displayMin")).IsValid())
				{
					if (!ReadRollInteger(*Roll, TEXT("displayMin"), RollPointer, Cell.RollRange.DisplayMinimum, State)) { return false; }
					Cell.RollRange.bHasDisplayMinimum = true;
				}
				if (FindExactField(*Roll, TEXT("displayMax")).IsValid())
				{
					if (!ReadRollInteger(*Roll, TEXT("displayMax"), RollPointer, Cell.RollRange.DisplayMaximum, State)) { return false; }
					Cell.RollRange.bHasDisplayMaximum = true;
				}
				if (Cell.Blocks.IsEmpty())
				{
					const bool bExact = FindExactField(*Roll, TEXT("exact")).IsValid();
					auto Display = [&](const TCHAR* BoundKey, const TCHAR* DisplayKey)
					{
						FString Text;
						const auto Override = FindExactField(*Roll, DisplayKey);
						(Override.IsValid() ? Override : FindExactField(*Roll, BoundKey))->TryGetString(Text);
						if (bPad && Text.Len() < 2) { Text = TEXT("0") + Text; }
						return Text;
					};
					FString Label = bExact ? Display(TEXT("exact"), TEXT("displayMin")) : Display(TEXT("min"), TEXT("displayMin")) + TEXT("-") + Display(TEXT("max"), TEXT("displayMax"));
					FDnd5eContentBlock Block;
					if (!ReadContent(MakeShared<FJsonValueString>(Label), Pointer, Block, State, Depth + 1)) { return false; }
					Cell.Blocks.Add(MoveTemp(Block));
				}
			}
			if (!Cell.bHasRollRange && Cell.Blocks.IsEmpty()) { return Fail(State, Codes::MissingRequiredField, Pointer, TEXT("A table cell needs entry or roll.")); }
		}
		OutCell = MoveTemp(Cell);
		return true;
	}

	bool ReadTableRow(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, FDnd5eTableRowContent& OutRow, FReadState& State, int32 Depth)
	{
		const TArray<TSharedPtr<FJsonValue>>* Cells = nullptr;
		FDnd5eTableRowContent Row;
		if (Value && Value->Type == EJson::Object)
		{
			const auto Wrapper = Value->AsObject();
			FString Type, Style;
			if (!CheckAllowedKeys(*Wrapper, {TEXT("type"), TEXT("style"), TEXT("row")}, Pointer, State) ||
				!ReadRequiredString(*Wrapper, TEXT("type"), Pointer, Type, State)) { return false; }
			if (Type != TEXT("row")) { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Expected a row wrapper.")); }
			const auto Hint = FindExactField(*Wrapper, TEXT("style"));
			if (Hint && (!Hint->TryGetString(Style) || Style != TEXT("row-indent-first")))
			{ return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("style")), TEXT("Unknown table row style.")); }
			if (Hint) { Row.Presentation.AddTag(Dnd5e::Content::Presentation::IndentFirstCell); }
			if (!ReadRequiredArray(*Wrapper, TEXT("row"), Pointer, Cells, State)) { return false; }
		}
		else if (!RequireArray(Value, Pointer, Cells, State)) { return false; }
		const FString CellsAt = Value->Type == EJson::Object ? AppendPointer(Pointer, TEXT("row")) : Pointer;
		for (int32 Index = 0; Index < Cells->Num(); ++Index)
		{
			FDnd5eTableCellContent Cell;
			if (!ReadTableCell((*Cells)[Index], AppendPointer(CellsAt, FString::FromInt(Index)), Cell, State, Depth + 1)) { return false; }
			Row.Cells.Add(MoveTemp(Cell));
		}
		OutRow = MoveTemp(Row);
		return true;
	}

	bool ReadTable(const FJsonObject& Object, const FString& Pointer, FDnd5eContentBlock& OutBlock, FDnd5eContentMetadata Metadata, FReadState& State, int32 Depth)
	{
		if (const auto Data = FindExactField(Object, TEXT("data")))
		{
			TSharedPtr<FJsonObject> Hints;
			if (!RequireObject(Data, AppendPointer(Pointer, TEXT("data")), Hints, State)) { return false; }
		}
		if ((FindExactField(Object, TEXT("data")) || FindExactField(Object, TEXT("srd52"))) &&
			!SerializeValue(MakeShared<FJsonValueObject>(MakeShared<FJsonObject>(Object)), Metadata.AdditionalMetadataJson, Pointer, State))
		{
			return false;
		}
		FDnd5eTableContent Table;
		if (!ReadInlineField(Object, TEXT("caption"), Pointer, Table.Caption, State, Depth)) { return false; }
		if (!ReadBlockField(Object, TEXT("intro"), Pointer, Table.Intro, State, Depth) || !ReadBlockField(Object, TEXT("footnotes"), Pointer, Table.Footnotes, State, Depth) || !ReadBlockField(Object, TEXT("outro"), Pointer, Table.Outro, State, Depth)) { return false; }
		if (!ReadOptionalBool(Object, TEXT("isStriped"), Pointer, Table.bStripedRows, State) || !ReadOptionalBool(Object, TEXT("isNameGenerator"), Pointer, Table.bIsNameGenerator, State)) { return false; }
		if (const auto Labels = FindExactField(Object, TEXT("colLabels")))
		{
			if (FindExactField(Object, TEXT("colLabelRows")).IsValid()) { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Simultaneous colLabels/colLabelRows needs a separate grouping policy.")); }
			FDnd5eTableRowContent Row;
			if (!ReadTableRow(Labels, AppendPointer(Pointer, TEXT("colLabels")), Row, State, Depth)) { return false; }
			Table.HeaderRows.Add(MoveTemp(Row));
		}
		if (const auto LabelRows = FindExactField(Object, TEXT("colLabelRows")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
			if (!RequireArray(LabelRows, AppendPointer(Pointer, TEXT("colLabelRows")), Values, State)) { return false; }
			for (int32 Index = 0; Index < Values->Num(); ++Index)
			{
				FDnd5eTableRowContent Row;
				if (!ReadTableRow((*Values)[Index], AppendPointer(AppendPointer(Pointer, TEXT("colLabelRows")), FString::FromInt(Index)), Row, State, Depth)) { return false; }
				Table.HeaderRows.Add(MoveTemp(Row));
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!ReadRequiredArray(Object, TEXT("rows"), Pointer, Rows, State)) { return false; }
		int32 ColumnCount = 0;
		for (const auto& Row : Table.HeaderRows) { int32 Width = 0; for (const auto& Cell : Row.Cells) { if (Cell.ColumnSpan > MAX_int32 - Width) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Table width overflow.")); } Width += Cell.ColumnSpan; } ColumnCount = FMath::Max(ColumnCount, Width); }
		for (int32 Index = 0; Index < Rows->Num(); ++Index)
		{
			FDnd5eTableRowContent Row;
			if (!ReadTableRow((*Rows)[Index], AppendPointer(AppendPointer(Pointer, TEXT("rows")), FString::FromInt(Index)), Row, State, Depth)) { return false; }
			int32 Width = 0;
			for (const auto& Cell : Row.Cells) { if (Cell.ColumnSpan > MAX_int32 - Width) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Table width overflow.")); } Width += Cell.ColumnSpan; }
			ColumnCount = FMath::Max(ColumnCount, Width);
			Table.Rows.Add(MoveTemp(Row));
		}
		if (ColumnCount > 4096) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Table expansion exceeds 4096 columns.")); }
		Table.Columns.SetNum(ColumnCount);
		if (const auto Styles = FindExactField(Object, TEXT("colStyles")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
			if (!RequireArray(Styles, AppendPointer(Pointer, TEXT("colStyles")), Values, State)) { return false; }
			if (Values->Num() > 4096) { return Fail(State, Codes::ResourceLimitExceeded, Pointer, TEXT("Table styles exceed 4096 columns.")); }
			if (Values->Num() > Table.Columns.Num()) { Table.Columns.SetNum(Values->Num()); }
			bool bUnmodeled = false;
			for (int32 Index = 0; Index < Values->Num(); ++Index)
			{
				FString Style;
				if ((*Values)[Index]->Type != EJson::String || !(*Values)[Index]->TryGetString(Style)) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("colStyles")), TEXT("Expected column-style strings.")); }
				TArray<FString> Classes;
				Style.ParseIntoArrayWS(Classes);
				for (const FString& Class : Classes)
				{
					if (Class.Equals(TEXT("text-center"), ESearchCase::CaseSensitive)) { Table.Columns[Index].Alignment = EDnd5eContentAlignment::Center; }
					else if (Class.Equals(TEXT("text-right"), ESearchCase::CaseSensitive)) { Table.Columns[Index].Alignment = EDnd5eContentAlignment::Right; }
					else if (Class.Equals(TEXT("text-left"), ESearchCase::CaseSensitive)) { Table.Columns[Index].Alignment = EDnd5eContentAlignment::Left; }
					else if (Class.Equals(TEXT("no-wrap"), ESearchCase::CaseSensitive)) { Table.Columns[Index].Presentation.AddTag(Dnd5e::Content::Presentation::NoWrap); }
					else if (Class.Equals(TEXT("bold"), ESearchCase::CaseSensitive)) { Table.Columns[Index].Presentation.AddTag(Dnd5e::Content::Formatting::Bold); }
					else if (Class.StartsWith(TEXT("col-"), ESearchCase::CaseSensitive))
					{
						FString Digits = Class.Mid(4);
						bool bValid = !Digits.IsEmpty();
						int32 DashCount = 0;
						for (TCHAR Character : Digits) { if (Character == TEXT('-')) { ++DashCount; } else if (Character < TEXT('0') || Character > TEXT('9')) { bValid = false; } }
						bValid &= DashCount <= 1 && !Digits.StartsWith(TEXT("-")) && !Digits.EndsWith(TEXT("-"));
						Digits.ReplaceInline(TEXT("-"), TEXT("."));
						float Weight = 0.0f;
						if (bValid && LexTryParseString(Weight, *Digits) && FMath::IsFinite(Weight) && Weight > 0.0f) { Table.Columns[Index].bHasWidthWeight = true; Table.Columns[Index].WidthWeight = Weight; }
						else { bUnmodeled = true; }
					}
					else { bUnmodeled = true; }
				}
			}
			if (bUnmodeled && !PreservePresentation(Object, TEXT("colStyles"), Metadata, Pointer, State)) { return false; }
		}
		OutBlock = MakeBlock(Dnd5e::Content::Block::Table, Table, Metadata);
		return true;
	}

	bool ReadPublishedTable(const FJsonObject& Object, const FString& Pointer, FDnd5eContentBlock& OutBlock, FReadState& State)
	{
		if (!ConsumeContentBudget(Pointer, State)) { return false; }
		return ReadTable(Object, Pointer, OutBlock, MakeContentMetadata(Pointer, State), State, 0);
	}

	static bool ReadItemEntryReferenceBlock(const FString& Uid, const FString& SourceReference, const FString& Pointer,
		const FDnd5eContentMetadata& Metadata, FDnd5eContentBlock& OutBlock, FReadState& State, int32 Depth)
	{
		TArray<FString> Parts;
		Uid.ParseIntoArray(Parts, TEXT("|"), false);
		FDnd5eParagraphContent Paragraph;
		if (Parts.IsEmpty() || Parts.Num() > 2 || (Parts.Num() == 2 && Parts[1].TrimStartAndEnd().IsEmpty()))
		{
			UnsupportedInline(SourceReference, Pointer, Paragraph.Inlines, State);
		}
		else if (!ReadRecordReference(TEXT("itemEntry"), Parts, SourceReference, Pointer, Paragraph.Inlines, State, Depth + 1))
		{
			return false;
		}
		OutBlock = MakeBlock(Dnd5e::Content::Block::Paragraph, Paragraph, Metadata);
		return true;
	}

	bool ReadSpellcastingSection(const TSharedPtr<FJsonValue>& Value, const FJsonObject& Object,
		const FString& Pointer, FDnd5eContentBlock& OutBlock, FDnd5eContentMetadata Metadata, FReadState& State, int32 Depth)
	{
		if (!HasOnlyKeys(Object, {TEXT("type"), TEXT("name"), TEXT("headerEntries"), TEXT("footerEntries"),
			TEXT("spells"), TEXT("ability"), TEXT("constant"), TEXT("will"), TEXT("ritual"), TEXT("daily"),
			TEXT("rest"), TEXT("restLong"), TEXT("weekly"), TEXT("monthly"), TEXT("yearly"),
			TEXT("source"), TEXT("page"), TEXT("id")}))
		{
			return UnsupportedBlock(Value, Pointer, OutBlock, State);
		}
		FDnd5eSectionContent Section;
		if (!ReadInlineField(Object, TEXT("name"), Pointer, Section.Heading, State, Depth) ||
			!ReadBlockField(Object, TEXT("headerEntries"), Pointer, Section.Blocks, State, Depth)) { return false; }
		for (const TCHAR* Key : {TEXT("constant"), TEXT("will"), TEXT("ritual")})
		{
			const auto Entries = FindExactField(Object, Key);
			if (!Entries) { continue; }
			FDnd5eSectionContent Group;
			const FString Label = FCString::Strcmp(Key, TEXT("will")) == 0 ? TEXT("At will") :
				FCString::Strcmp(Key, TEXT("ritual")) == 0 ? TEXT("Rituals") : TEXT("Constant");
			const FString Path = AppendPointer(Pointer, Key);
			if (!ReadInlines(Label, Path, Group.Heading, State, Depth + 1) ||
				!ReadBlocks(Entries, Path, Group.Blocks, State, Depth + 1)) { return false; }
			Section.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Section, Group, MakeContentMetadata(Path, State)));
		}
		for (const TCHAR* Key : {TEXT("daily"), TEXT("rest"), TEXT("restLong"), TEXT("weekly"), TEXT("monthly"), TEXT("yearly")})
		{
			const auto Entries = FindExactField(Object, Key);
			if (!Entries) { continue; }
			TSharedPtr<FJsonObject> Uses;
			const FString Path = AppendPointer(Pointer, Key);
			if (!RequireObject(Entries, Path, Uses, State)) { return false; }
			for (const auto& Pair : Uses->Values)
			{
				const FString UseKey(Pair.Key.Len(), *Pair.Key);
				const bool bEach = UseKey.EndsWith(TEXT("e"), ESearchCase::CaseSensitive);
				int32 Count = 0;
				if (!TryParseBoundedIntegerToken(bEach ? UseKey.LeftChop(1) : UseKey, 1, 99, Count))
				{
					return Fail(State, Codes::InvalidFieldValue, AppendPointer(Path, UseKey), TEXT("Invalid spell use count."));
				}
				static const TMap<FString, FString> Labels = {
					{TEXT("daily"), TEXT("Daily")}, {TEXT("rest"), TEXT("Short rest")}, {TEXT("restLong"), TEXT("Long rest")},
					{TEXT("weekly"), TEXT("Weekly")}, {TEXT("monthly"), TEXT("Monthly")}, {TEXT("yearly"), TEXT("Yearly")}
				};
				FDnd5eSectionContent Group;
				const FString Label = Labels.FindChecked(FString(Key)) +
					FString::Printf(TEXT(" (%d%s)"), Count, bEach ? TEXT(" each") : TEXT(""));
				const FString UsePath = AppendPointer(Path, UseKey);
				if (!ReadInlines(Label, UsePath, Group.Heading, State, Depth + 1) ||
					!ReadBlocks(Pair.Value, UsePath, Group.Blocks, State, Depth + 1)) { return false; }
				Section.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Section, Group, MakeContentMetadata(UsePath, State)));
			}
		}
		if (const auto Spells = FindExactField(Object, TEXT("spells")))
		{
			TSharedPtr<FJsonObject> Levels;
			const FString LevelsPointer = AppendPointer(Pointer, TEXT("spells"));
			if (!RequireObject(Spells, LevelsPointer, Levels, State)) { return false; }
			for (int32 Level = 0; Level <= 9; ++Level)
			{
				const FString Key = FString::FromInt(Level);
				const auto LevelValue = FindExactField(*Levels, *Key);
				if (!LevelValue) { continue; }
				const FString Path = AppendPointer(LevelsPointer, Key);
				TSharedPtr<FJsonObject> Row;
				if (!RequireObject(LevelValue, Path, Row, State)) { return false; }
				if (!HasOnlyKeys(*Row, {TEXT("slots"), TEXT("spells"), TEXT("lower")}))
				{
					return UnsupportedBlock(Value, Pointer, OutBlock, State);
				}
				FDnd5eSectionContent Group;
				FString Label = Level == 0 ? TEXT("Cantrips") : TEXT("Level ") + Key;
				FString Literal;
				if (FindExactField(*Row, TEXT("lower")))
				{
					int32 Lower = 0;
					if (!ReadRequiredInteger(*Row, TEXT("lower"), Path, 0, Level, Lower, Literal, State)) { return false; }
					Label = FString::Printf(TEXT("Levels %d-%d"), Lower, Level);
				}
				if (FindExactField(*Row, TEXT("slots")))
				{
					int32 Slots = 0;
					if (!ReadRequiredInteger(*Row, TEXT("slots"), Path, 0, MAX_int32, Slots, Literal, State)) { return false; }
					Label += FString::Printf(TEXT(" (%d slots)"), Slots);
				}
				else if (Level == 0) { Label += TEXT(" (at will)"); }
				TSharedPtr<FJsonValue> Entries;
				if (!ReadInlines(Label, Path, Group.Heading, State, Depth + 1) ||
					!ReadRequiredValue(*Row, TEXT("spells"), EJson::Array, Path, Entries, State) ||
					!ReadBlocks(Entries, AppendPointer(Path, TEXT("spells")), Group.Blocks, State, Depth + 1)) { return false; }
				auto GroupMetadata = MakeContentMetadata(Path, State);
				Section.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Section, Group, GroupMetadata));
			}
			for (const auto& Pair : Levels->Values)
			{
				int32 Level = 0;
				if (!TryParseBoundedIntegerToken(FString(Pair.Key.Len(), *Pair.Key), 0, 9, Level))
				{
					return UnsupportedBlock(Value, Pointer, OutBlock, State);
				}
			}
		}
		TArray<FDnd5eContentBlock> Footer;
		if (!ReadBlockField(Object, TEXT("footerEntries"), Pointer, Footer, State, Depth)) { return false; }
		Section.Blocks.Append(MoveTemp(Footer));
		if (!SerializeValue(Value, Metadata.AdditionalMetadataJson, Pointer, State)) { return false; }
		OutBlock = MakeBlock(Dnd5e::Content::Block::Section, Section, Metadata);
		return true;
	}

	static bool ReadInlineObjectBlock(const TSharedPtr<FJsonValue>& Value, const FString& Pointer,
		FDnd5eContentMetadata Metadata, FDnd5eContentBlock& OutBlock, FReadState& State)
	{
		const auto& Wrapper=*Value->AsObject();
		const auto Kind=FindExactField(Wrapper,TEXT("statblockType"));
		const auto Data=FindExactField(Wrapper,TEXT("statblockData"));
		auto Preserve=[&](){return UnsupportedBlock(Value,Pointer,OutBlock,State);};
		if (!HasOnlyKeys(Wrapper,{TEXT("type"),TEXT("statblockType"),TEXT("statblockData")})||
			!Kind||Kind->Type!=EJson::String||!Kind->AsString().Equals(TEXT("object"),ESearchCase::CaseSensitive)||
			!Data||Data->Type!=EJson::Object) { return Preserve(); }

		const auto& O=*Data->AsObject();
		const FString At=AppendPointer(Pointer,TEXT("statblockData"));
		const auto Speed=FindExactField(O,TEXT("speed"));
		if (!HasOnlyKeys(O,{TEXT("name"),TEXT("source"),TEXT("page"),TEXT("objectType"),TEXT("creatureType"),
			TEXT("isNpc"),TEXT("size"),TEXT("speed"),TEXT("hp"),TEXT("immune"),TEXT("conditionImmune")})||
			!Speed||Speed->Type!=EJson::Object||!HasOnlyKeys(*Speed->AsObject(),{TEXT("walk")})) { return Preserve(); }

		FDnd5eInlineObjectContent Object;
		FString Literal;
		if (!ReadRequiredString(O,TEXT("name"),At,Object.Name,State)||!ReadRequiredString(O,TEXT("source"),At,Object.SourceId,State)||
			!ReadRequiredString(O,TEXT("objectType"),At,Object.ObjectType,State)||!ReadRequiredString(O,TEXT("creatureType"),At,Object.CreatureType,State)||
			!ReadOptionalBool(O,TEXT("isNpc"),At,Object.bIsNpc,State)||!ReadRequiredInteger(O,TEXT("hp"),At,0,MAX_int32,Object.HitPoints,Literal,State)) { return false; }
		if (const auto Page=FindExactField(O,TEXT("page"));Page&&!ReadPage(Page,AppendPointer(At,TEXT("page")),Object.Page,State)) { return false; }
		Object.WalkingSpeed.Unit=EDnd5eDistanceUnit::Feet;
		const auto Walk=FindExactField(*Speed->AsObject(),TEXT("walk"));
		if (!Walk) { return Preserve(); }
		if (!ReadNonnegativeNumber(Walk,AppendPointer(AppendPointer(At,TEXT("speed")),TEXT("walk")),Object.WalkingSpeed.Amount,State)) { return false; }
		for (const TCHAR* Field:{TEXT("size"),TEXT("immune"),TEXT("conditionImmune")})
		{
			const bool bSize=FCString::Strcmp(Field,TEXT("size"))==0;
			if (!bSize&&!FindExactField(O,Field)) { continue; }
			const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
			if (!ReadRequiredArray(O,Field,At,Items,State)) { return false; }
			if (Items->Num()>1024|| (bSize&&Items->IsEmpty())) { return Fail(State,Codes::InvalidFieldValue,AppendPointer(At,Field),TEXT("Invalid inline object list size.")); }
			for (const auto& Item:*Items)
			{
				if (Item->Type!=EJson::String) { return Preserve(); }
				const FString Label=Item->AsString();
				if (bSize)
				{
					const auto Size=SizeFromCode(Label);
					if (Size==EDnd5eSize::Unspecified) { return Preserve(); }
					Object.Sizes.Add(Size);
				}
				else if (FCString::Strcmp(Field,TEXT("immune"))==0) { Object.DamageImmunities.Add(Label); }
				else { Object.ConditionImmunities.Add(Label); }
			}
		}
		if (!SerializeValue(Value,Metadata.AdditionalMetadataJson,Pointer,State)) { return false; }
		OutBlock=MakeBlock(Dnd5e::Content::Block::InlineObject,Object,Metadata);
		return true;
	}

	// Structured inline runs can mix plain text with links to local tools.
	static bool ReadInlineRun(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, const FDnd5eContentMetadata& Metadata,
		FDnd5eContentBlock& OutBlock, FReadState& State, int32 Depth)
	{
		const auto Object = Value->AsObject();
		if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("entries")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
		const FString Path = AppendPointer(Pointer, TEXT("entries"));
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (!RequireArray(FindExactField(*Object, TEXT("entries")), Path, Items, State)) { return false; }
		FDnd5eParagraphContent Paragraph;
		for (int32 I = 0; I < Items->Num(); ++I)
		{
			const auto& Item = (*Items)[I];
			const FString At = AppendPointer(Path, FString::FromInt(I));
			if (Item->Type == EJson::String)
			{
				TArray<FDnd5eInlineContent> Run;
				if (!ReadInlines(Item->AsString(), At, Run, State, Depth + 1)) { return false; }
				Paragraph.Inlines.Append(MoveTemp(Run)); continue;
			}
			if (Item->Type != EJson::Object) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			const auto Link = Item->AsObject();
			const auto Type = FindExactField(*Link, TEXT("type"));
			if (!Type || Type->Type != EJson::String || Type->AsString() != TEXT("link") ||
				!HasOnlyKeys(*Link, {TEXT("type"), TEXT("href"), TEXT("entry")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			TSharedPtr<FJsonObject> Href;
			const FString HrefAt = AppendPointer(At, TEXT("href"));
			FString Kind, Label, Page, Hash, Json;
			if (!RequireObject(FindExactField(*Link, TEXT("href")), HrefAt, Href, State) ||
				!ReadRequiredString(*Href, TEXT("type"), HrefAt, Kind, State)) { return false; }
			if (Kind != TEXT("internal") || !HasOnlyKeys(*Href, {TEXT("type"), TEXT("path"), TEXT("hash")}))
			{ return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			if (!ConsumeContentBudget(At, State) || !ReadRequiredString(*Link, TEXT("entry"), At, Label, State) ||
				!ReadRequiredString(*Href, TEXT("path"), HrefAt, Page, State) ||
				(FindExactField(*Href, TEXT("hash")) && !ReadRequiredString(*Href, TEXT("hash"), HrefAt, Hash, State)) ||
				!SerializeValue(Item, Json, At, State)) { return false; }
			bool Handled = false;
			if (!ReadDestination(TEXT("5etools"), {Label, Page, Hash}, Json, At, Paragraph.Inlines, State, Depth + 1, Handled)) { return false; }
		}
		OutBlock = MakeBlock(Dnd5e::Content::Block::Paragraph, Paragraph, Metadata);
		return true;
	}

	bool ReadContent(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, FDnd5eContentBlock& OutBlock, FReadState& State, int32 Depth)
	{
		if (!CheckContentDepth(Depth, Pointer, State)) { return false; }
		if (!Value.IsValid()) { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Missing Content value.")); }
		if (!ConsumeContentBudget(Pointer, State)) { return false; }
		auto Metadata = MakeContentMetadata(Pointer, State);
		if (Value->Type == EJson::String)
		{
			FString Text;
			Value->TryGetString(Text);
			constexpr TCHAR ItemEntryPrefix[] = TEXT("{#itemEntry ");
			constexpr int32 ItemEntryPrefixLength = UE_ARRAY_COUNT(ItemEntryPrefix) - 1;
			if (Text.StartsWith(ItemEntryPrefix, ESearchCase::CaseSensitive) && Text.EndsWith(TEXT("}"), ESearchCase::CaseSensitive))
			{
				const FString Uid = Text.Mid(ItemEntryPrefixLength, Text.Len() - ItemEntryPrefixLength - 1);
				return ReadItemEntryReferenceBlock(Uid, Text, Pointer, Metadata, OutBlock, State, Depth);
			}
			FDnd5eParagraphContent Paragraph;
			if (!ReadInlines(Text, Pointer, Paragraph.Inlines, State, Depth + 1)) { return false; }
			OutBlock = MakeBlock(Dnd5e::Content::Block::Paragraph, Paragraph, Metadata);
			return true;
		}
		if (Value->Type == EJson::Number)
		{
			FDnd5eNumberContent Number;
			if (!ReadNumberValue(Value, Pointer, Number.Value, State)) { return false; }
			FDnd5eParagraphContent Paragraph;
			Paragraph.Inlines.Add(MakeInline(Dnd5e::Content::Inline::Number, Number, Metadata));
			OutBlock = MakeBlock(Dnd5e::Content::Block::Paragraph, Paragraph, Metadata);
			return true;
		}
		if (Value->Type == EJson::Array) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
		if (Value->Type != EJson::Object) { return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Content must be text, number, or an entry object.")); }
		const auto Object = Value->AsObject();
		FString Type;
		if (const auto TypeValue = FindExactField(*Object, TEXT("type")))
		{
			if (TypeValue->Type != EJson::String || !TypeValue->TryGetString(Type)) { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("type")), TEXT("Expected an entry-type string.")); }
		}
		else if (FindExactField(*Object, TEXT("entries")).IsValid()) { Type = TEXT("entries"); }
		else { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
		Metadata.SourceType = FindExactField(*Object, TEXT("type")).IsValid() ? Type : FString{};
		if (Type.Equals(TEXT("inline"), ESearchCase::CaseSensitive)) { return ReadInlineRun(Value, Pointer, Metadata, OutBlock, State, Depth); }
		if (Type.Equals(TEXT("bonus"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("bonusSpeed"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object,{TEXT("type"),TEXT("value")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
			FDnd5eNumberContent Number; const auto Amount=FindExactField(*Object,TEXT("value"));
			if (!Amount || !ReadNumberValue(Amount,AppendPointer(Pointer,TEXT("value")),Number.Value,State) || Number.Value.Kind!=EDnd5eNumberKind::Integer) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Bonus needs an integer value.")); }
			FString Display=FString::Printf(TEXT("%+d"),Number.Value.Integer);
			if (Type.Equals(TEXT("bonusSpeed"), ESearchCase::CaseSensitive)) { Display=Number.Value.Integer==0?TEXT("\u2014"):Display+TEXT(" ft."); }
			if (!ReadInlines(Display,Pointer,Number.Display,State,Depth+1) || !SerializeValue(Value,Metadata.AdditionalMetadataJson,Pointer,State)) { return false; }
			FDnd5eParagraphContent Paragraph; Paragraph.Inlines.Add(MakeInline(Dnd5e::Content::Inline::Number,Number,Metadata));
			OutBlock=MakeBlock(Dnd5e::Content::Block::Paragraph,Paragraph,Metadata); return true;
		}
		if (Type.Equals(TEXT("dice"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object,{TEXT("type"),TEXT("toRoll"),TEXT("rollable")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
			bool Rollable=false; if (!ReadOptionalBool(*Object,TEXT("rollable"),Pointer,Rollable,State)) { return false; }
			const TArray<TSharedPtr<FJsonValue>>* Terms=nullptr;
			if (!ReadRequiredArray(*Object,TEXT("toRoll"),Pointer,Terms,State)) { return false; }
			if (Terms->IsEmpty() || Terms->Num()>100) { return Fail(State,Codes::ResourceLimitExceeded,Pointer,TEXT("Invalid dice term count.")); }
			TArray<FString> Parts;
			for (int32 Index=0;Index<Terms->Num();++Index)
			{
				TSharedPtr<FJsonObject> Term; int32 Number=0,Faces=0; FString Literal; const FString At=AppendPointer(AppendPointer(Pointer,TEXT("toRoll")),FString::FromInt(Index));
				if (!RequireObject((*Terms)[Index],At,Term,State) || !ReadRequiredInteger(*Term,TEXT("number"),At,1,MAX_int32,Number,Literal,State) || !ReadRequiredInteger(*Term,TEXT("faces"),At,2,MAX_int32,Faces,Literal,State)) { return false; }
				if (!HasOnlyKeys(*Term,{TEXT("number"),TEXT("faces")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
				Parts.Add(FString::Printf(TEXT("%dd%d"),Number,Faces));
			}
			FDnd5eDiceExpression Dice; Dice.Expression=FString::Join(Parts,TEXT(" + ")); Dice.Syntax=TEXT("5etools");
			FDnd5eAnnotationContent Annotation; Annotation.Kind=Dnd5e::Content::Annotation::DiceRoll;
			Annotation.Value=FInstancedStruct::Make<FDnd5eDiceExpression>(Dice); Annotation.SourceFormat=TEXT("5etools");
			if (!SerializeValue(Value,Annotation.SourceAnnotation,Pointer,State) || !ReadInlines(Dice.Expression,Pointer,Annotation.Display,State,Depth+1)) { return false; }
			FDnd5eParagraphContent Paragraph; Paragraph.Inlines.Add(MakeInline(Dnd5e::Content::Inline::Annotation,Annotation,Metadata));
			OutBlock=MakeBlock(Dnd5e::Content::Block::Paragraph,Paragraph,Metadata); return true;
		}
		if (Type.Equals(TEXT("options"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("entries"), TEXT("count"), TEXT("style")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			FDnd5eChoiceContent Choice; FString Literal; TSharedPtr<FJsonValue> Entries;
			if (FindExactField(*Object, TEXT("count")))
			{
				Choice.bHasCount = true;
				if (!ReadRequiredInteger(*Object, TEXT("count"), Pointer, 1, MAX_int32, Choice.Count, Literal, State)) { return false; }
			}
			if (!ReadRequiredValue(*Object, TEXT("entries"), EJson::Array, Pointer, Entries, State) || !ReadBlocks(Entries, AppendPointer(Pointer, TEXT("entries")), Choice.Options, State, Depth + 1)) { return false; }
			if (Choice.bHasCount && Choice.Count>Choice.Options.Num()) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Choice count exceeds the available options.")); }
			if (!SerializeValue(Value, Metadata.AdditionalMetadataJson, Pointer, State)) { return false; }
			OutBlock = MakeBlock(Dnd5e::Content::Block::Choice, Choice, Metadata); return true;
		}
		if (Type.Equals(TEXT("refClassFeature"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("refSubclassFeature"), ESearchCase::CaseSensitive) ||
			Type.Equals(TEXT("refOptionalfeature"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("refFeat"), ESearchCase::CaseSensitive))
		{
			const bool CF = Type.Equals(TEXT("refClassFeature"), ESearchCase::CaseSensitive), SF = Type.Equals(TEXT("refSubclassFeature"), ESearchCase::CaseSensitive);
			const TCHAR* Field = CF ? TEXT("classFeature") : SF ? TEXT("subclassFeature") : Type.Equals(TEXT("refFeat"), ESearchCase::CaseSensitive) ? TEXT("feat") : TEXT("optionalfeature");
			FString Uid; if (!ReadRequiredString(*Object, Field, Pointer, Uid, State)) { return false; }
			FDnd5eReferenceContent Reference; Reference.SourceFormat = TEXT("5etools"); Reference.bHasTargetSelector = true;
			if (CF || SF)
			{
				if (!Dnd5e::Classes::ParseFeatureUid(Uid, CF ? Dnd5e::Category::ClassFeature : Dnd5e::Category::SubclassFeature, true, Reference.TargetSelector)) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
				Reference.bHasTargetRecordId = Dnd5e::Classes::TryMakeId(State.Context.DatasetNamespace, Reference.TargetSelector, Reference.TargetRecordId);
			}
			else
			{
				TArray<FString> Parts; Uid.ParseIntoArray(Parts, TEXT("|"), false); FString Display;
				if (!TryReadRecordSelector(Field, Parts, Reference.TargetSelector, Display)) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			}
			if (!SerializeValue(Value, Reference.SourceReference, Pointer, State) || !ReadInlines(Reference.TargetSelector.Name, Pointer, Reference.Display, State, Depth + 1)) { return false; }
			FDnd5eInlineContent Inline; Inline.Kind = Dnd5e::Content::Inline::Reference; Inline.Metadata = Metadata;
			Inline.Payload = FInstancedStruct::Make<FDnd5eReferenceContent>(Reference);
			FDnd5eParagraphContent Paragraph; Paragraph.Inlines.Add(MoveTemp(Inline));
			OutBlock = MakeBlock(Dnd5e::Content::Block::Paragraph, Paragraph, Metadata); return true;
		}
		if (Type.Equals(TEXT("refItemEntry"), ESearchCase::CaseSensitive))
		{
			const auto ValueUid = FindExactField(*Object, TEXT("itemEntry"));
			FString Uid;
			if (Object->Values.Num() != 2 || !ValueUid.IsValid() || ValueUid->Type != EJson::String || !ValueUid->TryGetString(Uid))
			{
				return UnsupportedBlock(Value, Pointer, OutBlock, State);
			}
			FString SourceReference;
			if (!SerializeValue(Value, SourceReference, Pointer, State)) { return false; }
			return ReadItemEntryReferenceBlock(Uid, SourceReference, Pointer, Metadata, OutBlock, State, Depth);
		}
		if (!ReadNodeMetadata(*Object, Pointer, Metadata, State)) { return false; }
		FReadState ChildState = State;
		ChildState.SourceId = Metadata.SourceId;
		ChildState.bUseFieldSourceId = State.bUseFieldSourceId && !FindExactField(*Object, TEXT("source")).IsValid();
  if (Type==TEXT("hr")&&HasOnlyKeys(*Object,{TEXT("type")}))
  {
   OutBlock=MakeBlock(Dnd5e::Content::Block::Paragraph,FDnd5eParagraphContent{},Metadata);return true;
  }
  if (Type==TEXT("abilityDc")||Type==TEXT("abilityAttackMod"))
  {
   if (!HasOnlyKeys(*Object,{TEXT("type"),TEXT("name"),TEXT("attributes"),TEXT("source"),TEXT("page"),TEXT("id")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
   FString Name;const TArray<TSharedPtr<FJsonValue>>* Attributes=nullptr;
   if (!ReadRequiredString(*Object,TEXT("name"),Pointer,Name,ChildState)||!ReadRequiredArray(*Object,TEXT("attributes"),Pointer,Attributes,ChildState)) { return false; }
   if (Attributes->IsEmpty()||Attributes->Num()>6) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Formula needs one to six ability alternatives.")); }
   FDnd5eAbilityFormula Formula;Formula.Base=Type==TEXT("abilityDc")?8:0;Formula.bAddProficiencyBonus=true;TArray<FString> Names;
   const struct { const TCHAR* Key;FGameplayTag Tag;const TCHAR* Name; } Abilities[]={{TEXT("str"),Dnd5e::Ability::Strength,TEXT("Strength")},{TEXT("dex"),Dnd5e::Ability::Dexterity,TEXT("Dexterity")},{TEXT("con"),Dnd5e::Ability::Constitution,TEXT("Constitution")},{TEXT("int"),Dnd5e::Ability::Intelligence,TEXT("Intelligence")},{TEXT("wis"),Dnd5e::Ability::Wisdom,TEXT("Wisdom")},{TEXT("cha"),Dnd5e::Ability::Charisma,TEXT("Charisma")}};
   for (int32 I=0;I<Attributes->Num();++I)
   {
    const auto& A=(*Attributes)[I];const FString At=AppendPointer(AppendPointer(Pointer,TEXT("attributes")),FString::FromInt(I));
    if (A->Type!=EJson::String) { return Fail(State,Codes::InvalidFieldValue,At,TEXT("Formula attribute must be a string.")); }
    if (A->AsString()==TEXT("spellcasting")) { if (Attributes->Num()!=1) { return Fail(State,Codes::InvalidFieldValue,At,TEXT("Contextual spellcasting ability cannot be mixed with fixed abilities.")); } Formula.bUseSpellcastingAbility=true;Names.Add(TEXT("spellcasting ability"));continue; }
    const auto* Found=Algo::FindByPredicate(Abilities,[&](const auto& X){return A->AsString()==X.Key;});
    if (!Found||Formula.Abilities.HasTagExact(Found->Tag)) { return Fail(State,Codes::UnsupportedRequiredValue,At,TEXT("Unknown or duplicate formula ability.")); }
    Formula.Abilities.AddTag(Found->Tag);Names.Add(Found->Name);
   }
   FDnd5eAnnotationContent Annotation;Annotation.Kind=Type==TEXT("abilityDc")?Dnd5e::Content::Annotation::DifficultyClass:Dnd5e::Content::Annotation::AttackRoll;
   Annotation.Value=FInstancedStruct::Make<FDnd5eAbilityFormula>(Formula);Annotation.SourceFormat=TEXT("5etools");
   const FString Display=Name+(Type==TEXT("abilityDc")?TEXT(" save DC = 8 + "):TEXT(" attack modifier = "))+TEXT("Proficiency Bonus + ")+FString::Join(Names,TEXT(" or "))+TEXT(" modifier")+(Names.Num()>1?TEXT(" (your choice)"):TEXT(""));
   if (!SerializeValue(Value,Annotation.SourceAnnotation,Pointer,State)||!ReadInlines(Display,Pointer,Annotation.Display,ChildState,Depth+1)) { return false; }
   FDnd5eParagraphContent P;P.Inlines.Add(MakeInline(Dnd5e::Content::Inline::Annotation,Annotation,Metadata));OutBlock=MakeBlock(Dnd5e::Content::Block::Paragraph,P,Metadata);return true;
  }
  if (Type.Equals(TEXT("statblockInline"),ESearchCase::CaseSensitive))
  { return ReadInlineObjectBlock(Value,Pointer,Metadata,OutBlock,State); }
  if (Type==TEXT("statblock"))
  {
   if (!HasOnlyKeys(*Object,{TEXT("type"),TEXT("tag"),TEXT("name"),TEXT("source"),TEXT("page"),TEXT("style"),TEXT("id")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
   FString Tag,Name,Source;
   if (!ReadRequiredString(*Object,TEXT("tag"),Pointer,Tag,State)||!ReadRequiredString(*Object,TEXT("name"),Pointer,Name,State)) { return false; }
   if (FindExactField(*Object,TEXT("source"))&&!ReadRequiredString(*Object,TEXT("source"),Pointer,Source,State)) { return false; }
   FDnd5eReferenceContent Ref;FString Display;
   if (!TryReadRecordSelector(Tag,{Name,Source},Ref.TargetSelector,Display)) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
   Ref.bHasTargetSelector=true;Ref.SourceFormat=TEXT("5etools");
   if (const auto Style=FindExactField(*Object,TEXT("style"));Style&&Style->Type!=EJson::String) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Stat block style must be a string.")); }
   if (!SerializeValue(Value,Ref.SourceReference,Pointer,State)||!SerializeValue(Value,Metadata.AdditionalMetadataJson,Pointer,State)||!ReadInlines(Display,Pointer,Ref.Display,ChildState,Depth+1)) { return false; }
   OutBlock=MakeBlock(Dnd5e::Content::Block::RecordReference,Ref,Metadata);return true;
  }
  if (Type==TEXT("tableGroup"))
  {
   if (!HasOnlyKeys(*Object,{TEXT("type"),TEXT("name"),TEXT("tables"),TEXT("data"),TEXT("source"),TEXT("page"),TEXT("id")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
   FDnd5eSectionContent Group;const TArray<TSharedPtr<FJsonValue>>* Tables=nullptr;
   if (!ReadInlineField(*Object,TEXT("name"),Pointer,Group.Heading,ChildState,Depth)||!ReadRequiredArray(*Object,TEXT("tables"),Pointer,Tables,ChildState)) { return false; }
   if (const auto Data=FindExactField(*Object,TEXT("data"));Data&&Data->Type!=EJson::Object) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Table group generator metadata must be an object.")); }
   for (int32 I=0;I<Tables->Num();++I)
   {
    const auto& T=(*Tables)[I];const FString At=AppendPointer(AppendPointer(Pointer,TEXT("tables")),FString::FromInt(I));
    if (T->Type!=EJson::Object||!FindExactField(*T->AsObject(),TEXT("type"))||FindExactField(*T->AsObject(),TEXT("type"))->Type!=EJson::String||FindExactField(*T->AsObject(),TEXT("type"))->AsString()!=TEXT("table")) { return Fail(State,Codes::InvalidFieldValue,At,TEXT("Table group children must be tables.")); }
    FDnd5eContentBlock Block;if (!ReadContent(T,At,Block,ChildState,Depth+1)) { return false; } Group.Blocks.Add(MoveTemp(Block));
   }
   if (!SerializeValue(Value,Metadata.AdditionalMetadataJson,Pointer,State)) { return false; } OutBlock=MakeBlock(Dnd5e::Content::Block::Section,Group,Metadata);return true;
  }
  if (Type==TEXT("item")||Type==TEXT("itemSub"))
  {
   if (!HasOnlyKeys(*Object,{TEXT("type"),TEXT("name"),TEXT("entry"),TEXT("entries"),TEXT("source"),TEXT("page"),TEXT("id")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
   FDnd5eSectionContent Item;const auto Entry=FindExactField(*Object,TEXT("entry")),Entries=FindExactField(*Object,TEXT("entries"));
   if (Entry.IsValid()==Entries.IsValid()) { return Fail(State,Codes::InvalidFieldValue,Pointer,TEXT("Standalone item needs exactly one entry or entries field.")); }
   if (!ReadInlineField(*Object,TEXT("name"),Pointer,Item.Heading,ChildState,Depth)) { return false; }
   if (Entries) { if (!ReadBlocks(Entries,AppendPointer(Pointer,TEXT("entries")),Item.Blocks,ChildState,Depth+1)) { return false; } }
   else { FDnd5eContentBlock Block;if (!ReadContent(Entry,AppendPointer(Pointer,TEXT("entry")),Block,ChildState,Depth+1)) { return false; } Item.Blocks.Add(MoveTemp(Block)); }
   OutBlock=MakeBlock(Dnd5e::Content::Block::Section,Item,Metadata);return true;
  }
		if (Type.Equals(TEXT("entries"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("section"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("variantInner"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("variantSub"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("entries"), TEXT("name"), TEXT("source"), TEXT("page"), TEXT("id"), TEXT("data")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
   if (const auto Data=FindExactField(*Object,TEXT("data")))
   {
    if (Data->Type!=EJson::Object||!HasOnlyKeys(*Data->AsObject(),{TEXT("isFeature"),TEXT("overwrite")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
    if (!SerializeValue(Data,Metadata.AdditionalMetadataJson,AppendPointer(Pointer,TEXT("data")),State)) { return false; }
   }
			FDnd5eSectionContent Section;
			TSharedPtr<FJsonValue> Entries;
			if (!ReadRequiredValue(*Object, TEXT("entries"), EJson::Array, Pointer, Entries, State)) { return false; }
			if (!ReadInlineField(*Object, TEXT("name"), Pointer, Section.Heading, ChildState, Depth) || !ReadBlocks(Entries, AppendPointer(Pointer, TEXT("entries")), Section.Blocks, ChildState, Depth + 1)) { return false; }
			OutBlock = MakeBlock(Dnd5e::Content::Block::Section, Section, Metadata);
		}
		else if (Type.Equals(TEXT("spellcasting"), ESearchCase::CaseSensitive))
		{
			return ReadSpellcastingSection(Value, *Object, Pointer, OutBlock, Metadata, ChildState, Depth);
		}
		else if (Type == TEXT("gallery"))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("name"), TEXT("images"), TEXT("source"), TEXT("page"), TEXT("id")}))
			{
				return UnsupportedBlock(Value, Pointer, OutBlock, State);
			}
			FDnd5eGalleryContent Gallery;
			if (!ReadInlineField(*Object, TEXT("name"), Pointer, Gallery.Heading, ChildState, Depth) ||
				!ReadImageBlocks(FindExactField(*Object, TEXT("images")), AppendPointer(Pointer, TEXT("images")),
					Gallery.Images, ChildState, Depth + 1)) { return false; }
			OutBlock = MakeBlock(Dnd5e::Content::Block::Gallery, Gallery, Metadata);
			return true;
		}
		else if (Type == TEXT("wrapper") || Type == TEXT("inlineBlock") || Type == TEXT("flowchart") || Type == TEXT("flowBlock") ||
			Type == TEXT("abilityGeneric"))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("name"), TEXT("source"), TEXT("page"), TEXT("id"),
				TEXT("wrappeds"), TEXT("entries"), TEXT("blocks"), TEXT("entry"), TEXT("attributes")}))
			{
				return UnsupportedBlock(Value, Pointer, OutBlock, State);
			}
			FDnd5eSectionContent Section;
			if (!ReadInlineField(*Object, TEXT("name"), Pointer, Section.Heading, ChildState, Depth)) { return false; }
			const TCHAR* Body = Type == TEXT("wrapper") ? TEXT("wrappeds") : Type == TEXT("flowchart") ? TEXT("blocks") : TEXT("entries");
			if (Type == TEXT("abilityGeneric"))
			{
				const FString At = AppendPointer(Pointer, TEXT("entry"));
				FDnd5eContentBlock Entry;
				if (!ReadContent(FindExactField(*Object, TEXT("entry")), At, Entry, ChildState, Depth + 1)) { return false; }
				Section.Blocks.Add(MoveTemp(Entry));
				if (FindExactField(*Object, TEXT("attributes")) &&
					!SerializeValue(Value, Metadata.AdditionalMetadataJson, Pointer, State)) { return false; }
			}
			else
			{
				const auto Entries = FindExactField(*Object, Body);
				if (!ReadBlocks(Entries, AppendPointer(Pointer, Body), Section.Blocks, ChildState, Depth)) { return false; }
			}
			OutBlock = MakeBlock(Dnd5e::Content::Block::Section, Section, Metadata);
			return true;
		}
		else if (Type.Equals(TEXT("image"), ESearchCase::CaseSensitive))
		{
			return ReadImage(*Object, Pointer, OutBlock, Metadata, ChildState, Depth);
		}
		else if (Type.Equals(TEXT("list"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("items"), TEXT("name"), TEXT("style"), TEXT("start"), TEXT("columns"), TEXT("source"), TEXT("page"), TEXT("id")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			FDnd5eListContent List;
			List.MarkerStyle = EDnd5eListMarkerStyle::Bullet;
			if (!ReadInlineField(*Object, TEXT("name"), Pointer, List.Heading, ChildState, Depth)) { return false; }
			FString Literal;
			if (FindExactField(*Object, TEXT("start")).IsValid() && !ReadRequiredInteger(*Object, TEXT("start"), Pointer, 0, MAX_int32, List.StartIndex, Literal, State)) { return false; }
			if (FindExactField(*Object, TEXT("columns")).IsValid())
			{
				if (!ReadRequiredInteger(*Object, TEXT("columns"), Pointer, 1, MAX_int32, List.ColumnCount, Literal, State)) { return false; }
				List.bHasColumnCount = true;
			}
			if (FindExactField(*Object, TEXT("style")).IsValid())
			{
				FString Style;
				if (!ReadRequiredString(*Object, TEXT("style"), Pointer, Style, State)) { return false; }
				if (Style.Equals(TEXT("list-decimal"), ESearchCase::CaseSensitive)) { List.MarkerStyle = EDnd5eListMarkerStyle::Decimal; }
				else if (Style.Equals(TEXT("list-lower-roman"), ESearchCase::CaseSensitive)) { List.MarkerStyle = EDnd5eListMarkerStyle::LowerRoman; }
				else if (Style.Equals(TEXT("list-upper-roman"), ESearchCase::CaseSensitive)) { List.MarkerStyle = EDnd5eListMarkerStyle::UpperRoman; }
				else if (Style.Equals(TEXT("list-no-bullets"), ESearchCase::CaseSensitive)) { List.MarkerStyle = EDnd5eListMarkerStyle::None; }
				else if (Style.Equals(TEXT("list-hang-notitle"), ESearchCase::CaseSensitive) || Style.Equals(TEXT("list-hang-subtrait"), ESearchCase::CaseSensitive))
				{
					List.Presentation.AddTag(Dnd5e::Content::Presentation::HangingList);
					List.MarkerStyle = EDnd5eListMarkerStyle::None;
				}
				else if (!PreservePresentation(*Object, TEXT("style"), Metadata, Pointer, State)) { return false; }
			}
			const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
			if (!ReadRequiredArray(*Object, TEXT("items"), Pointer, Items, State)) { return false; }
			for (int32 Index = 0; Index < Items->Num(); ++Index)
			{
				const auto& ItemValue = (*Items)[Index];
				const FString ItemPointer = AppendPointer(AppendPointer(Pointer, TEXT("items")), FString::FromInt(Index));
				FDnd5eListItemContent Item;
				Item.Metadata = MakeContentMetadata(ItemPointer, ChildState);
				const auto NestedType = ItemValue->Type == EJson::Object ? FindExactField(*ItemValue->AsObject(), TEXT("type")) : nullptr;
				if (NestedType.IsValid() && NestedType->Type == EJson::String && (NestedType->AsString().Equals(TEXT("list"), ESearchCase::CaseSensitive)||NestedType->AsString()==TEXT("refClassFeature")||NestedType->AsString()==TEXT("refSubclassFeature")||NestedType->AsString()==TEXT("refOptionalfeature")||NestedType->AsString()==TEXT("refFeat")))
				{
					FDnd5eContentBlock NestedList;
					if (!ReadContent(ItemValue, ItemPointer, NestedList, ChildState, Depth + 1)) { return false; }
					Item.Blocks.Add(MoveTemp(NestedList));
				}
				else if (ItemValue->Type == EJson::Object)
				{
					const auto ItemObject = ItemValue->AsObject();
					FString ItemType;
					if (!ReadRequiredString(*ItemObject, TEXT("type"), ItemPointer, ItemType, State)) { return false; }
					if ((!ItemType.Equals(TEXT("item"), ESearchCase::CaseSensitive) && ItemType!=TEXT("itemSpell") && !ItemType.Equals(TEXT("itemSub"), ESearchCase::CaseSensitive) && !ItemType.Equals(TEXT("entries"), ESearchCase::CaseSensitive) && !ItemType.Equals(TEXT("section"), ESearchCase::CaseSensitive)) || !HasOnlyKeys(*ItemObject, {TEXT("type"), TEXT("name"), TEXT("entries"), TEXT("entry"), TEXT("source"), TEXT("page"), TEXT("id"), TEXT("nameDot")}))
					{
						return UnsupportedBlock(Value, Pointer, OutBlock, State);
					}
					Item.Metadata.SourceType = ItemType;
					if (!ReadNodeMetadata(*ItemObject, ItemPointer, Item.Metadata, ChildState)) { return false; }
					if (FindExactField(*ItemObject,TEXT("nameDot"))&&!SerializeValue(ItemValue,Item.Metadata.AdditionalMetadataJson,ItemPointer,State)) { return false; }
					FReadState ItemState = ChildState;
					ItemState.SourceId = Item.Metadata.SourceId;
					ItemState.bUseFieldSourceId = ChildState.bUseFieldSourceId && !FindExactField(*ItemObject, TEXT("source")).IsValid();
					if (!ReadInlineField(*ItemObject, TEXT("name"), ItemPointer, Item.Label, ItemState, Depth + 1)) { return false; }
					const auto Entries = FindExactField(*ItemObject, TEXT("entries"));
					const auto Entry = FindExactField(*ItemObject, TEXT("entry"));
					if (Entries.IsValid() && Entry.IsValid()) { return Fail(State, Codes::InvalidFieldValue, ItemPointer, TEXT("An item cannot supply both entry and entries.")); }
					if (Entries.IsValid()) { if (!ReadBlocks(Entries, AppendPointer(ItemPointer, TEXT("entries")), Item.Blocks, ItemState, Depth + 1)) { return false; } }
					else if (Entry.IsValid())
					{
						FDnd5eContentBlock Block;
						if (!ReadContent(Entry, AppendPointer(ItemPointer, TEXT("entry")), Block, ItemState, Depth + 1)) { return false; }
						Item.Blocks.Add(MoveTemp(Block));
					}
					else { return Fail(State, Codes::MissingRequiredField, AppendPointer(ItemPointer, TEXT("entries")), TEXT("List item needs entry or entries.")); }
				}
				else
				{
					FDnd5eContentBlock Block;
					if (!ReadContent(ItemValue, ItemPointer, Block, ChildState, Depth + 1)) { return false; }
					Item.Blocks.Add(MoveTemp(Block));
				}
				List.Items.Add(MoveTemp(Item));
			}
			OutBlock = MakeBlock(Dnd5e::Content::Block::List, List, Metadata);
		}
		else if (Type.Equals(TEXT("table"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("caption"), TEXT("colLabels"), TEXT("colLabelRows"), TEXT("colStyles"), TEXT("rows"), TEXT("intro"), TEXT("footnotes"), TEXT("outro"), TEXT("isStriped"), TEXT("isNameGenerator"), TEXT("source"), TEXT("page"), TEXT("id"), TEXT("data"), TEXT("srd52")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			return ReadTable(*Object, Pointer, OutBlock, Metadata, ChildState, Depth);
		}
		else if (Type.Equals(TEXT("inset"), ESearchCase::CaseSensitive) || Type.Equals(TEXT("insetReadaloud"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("name"), TEXT("entries"), TEXT("source"), TEXT("page"), TEXT("id"), TEXT("data")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
   if (const auto Data=FindExactField(*Object,TEXT("data")))
   {
    if (Data->Type!=EJson::Object||!HasOnlyKeys(*Data->AsObject(),{TEXT("isFeature"),TEXT("overwrite")})) { return UnsupportedBlock(Value,Pointer,OutBlock,State); }
    if (!SerializeValue(Data,Metadata.AdditionalMetadataJson,AppendPointer(Pointer,TEXT("data")),State)) { return false; }
   }
			FDnd5eInsetContent Inset;
			TSharedPtr<FJsonValue> Entries;
			if (!ReadRequiredValue(*Object, TEXT("entries"), EJson::Array, Pointer, Entries, State)) { return false; }
			if (!ReadInlineField(*Object, TEXT("name"), Pointer, Inset.Heading, ChildState, Depth) || !ReadBlocks(Entries, AppendPointer(Pointer, TEXT("entries")), Inset.Blocks, ChildState, Depth + 1)) { return false; }
			if (Type.Equals(TEXT("insetReadaloud"), ESearchCase::CaseSensitive)) { Inset.Presentation.AddTag(Dnd5e::Content::Presentation::ReadAloud); }
			OutBlock = MakeBlock(Dnd5e::Content::Block::Inset, Inset, Metadata);
		}
		else if (Type.Equals(TEXT("quote"), ESearchCase::CaseSensitive))
		{
			if (!HasOnlyKeys(*Object, {TEXT("type"), TEXT("entries"), TEXT("by"), TEXT("from"), TEXT("skipMarks"), TEXT("skipItalics"), TEXT("style"), TEXT("source"), TEXT("page"), TEXT("id")})) { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
			if (const auto Style=FindExactField(*Object,TEXT("style")))
			{
				if (Style->Type!=EJson::String||!Style->AsString().Equals(TEXT("quote-pull"), ESearchCase::CaseSensitive))
				{ return UnsupportedBlock(Value,Pointer,OutBlock,State); }
				Metadata.AdditionalMetadataJson = TEXT("{\"style\":\"quote-pull\"}");
			}
			FDnd5eQuoteContent Quote;
			TSharedPtr<FJsonValue> Entries;
			if (!ReadRequiredValue(*Object, TEXT("entries"), EJson::Array, Pointer, Entries, State) || !ReadBlocks(Entries, AppendPointer(Pointer, TEXT("entries")), Quote.Blocks, ChildState, Depth + 1)) { return false; }
			if (const auto By = FindExactField(*Object, TEXT("by")))
			{
				if (By->Type == EJson::Array) { if (!ReadBlocks(By, AppendPointer(Pointer, TEXT("by")), Quote.Attribution, ChildState, Depth + 1)) { return false; } }
				else
				{
					FDnd5eContentBlock Block;
					if (!ReadContent(By, AppendPointer(Pointer, TEXT("by")), Block, ChildState, Depth + 1)) { return false; }
					Quote.Attribution.Add(MoveTemp(Block));
				}
			}
			if (!ReadInlineField(*Object, TEXT("from"), Pointer, Quote.Source, ChildState, Depth)) { return false; }
			bool bSkipMarks = false, bSkipItalics = false;
			if (!ReadOptionalBool(*Object, TEXT("skipMarks"), Pointer, bSkipMarks, State) || !ReadOptionalBool(*Object, TEXT("skipItalics"), Pointer, bSkipItalics, State)) { return false; }
			Quote.bShowQuotationMarks = !bSkipMarks;
			Quote.bItalicize = !bSkipItalics;
			OutBlock = MakeBlock(Dnd5e::Content::Block::Quote, Quote, Metadata);
		}
		else { return UnsupportedBlock(Value, Pointer, OutBlock, State); }
		return true;
	}
}
