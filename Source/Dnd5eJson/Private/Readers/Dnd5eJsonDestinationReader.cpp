// Developed by Neko Creative Technologies

#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5eJsonReader
{
	namespace
	{
		template<typename T> void AppendDestination(FGameplayTag Kind, T&& Value, const FString& Pointer,
			TArray<FDnd5eInlineContent>& Inlines, FReadState& State)
		{
			FDnd5eInlineContent Inline; Inline.Kind = Kind; Inline.Payload = FInstancedStruct::Make<T>(MoveTemp(Value));
			Inline.Metadata = MakeContentMetadata(Pointer, State); Inlines.Add(MoveTemp(Inline));
		}
		bool OptionalIndex(const TArray<FString>& Parts, int32 Index, bool& Has, int32& Value)
		{
			Has = Index < Parts.Num() && !Parts[Index].TrimStartAndEnd().IsEmpty(); Value = -1;
			return !Has || TryParseBoundedIntegerToken(Parts[Index].TrimStartAndEnd(), 0, MAX_int32, Value);
		}
	}

	bool TryReadAreaDestination(const TArray<FString>& Parts, FString& Label, FString& Anchor)
	{
		if (Parts.Num() < 2 || Parts.Num() > 3 || Parts[0].IsEmpty() || !IsValidIdentityText(Parts[1])) { return false; }
		const FString Flags = Parts.Num() == 3 ? Parts[2] : FString{};
		for (const TCHAR Flag : Flags)
		{
			if (Flag != TEXT('u') && Flag != TEXT('x')) { return false; }
		}
		Label = Flags.Contains(TEXT("x"), ESearchCase::CaseSensitive) ? Parts[0] :
			(Flags.Contains(TEXT("u"), ESearchCase::CaseSensitive) ? TEXT("Area ") : TEXT("area ")) + Parts[0];
		Anchor = Parts[1];
		return true;
	}

	bool ReadDestination(const FString& Tag, const TArray<FString>& Parts, const FString& Token, const FString& Pointer,
		TArray<FDnd5eInlineContent>& Inlines, FReadState& State, int32 Depth, bool& Handled)
	{
		if (Tag == TEXT("homebrew"))
		{
			Handled = true;
			if (Parts.IsEmpty() || Parts.Num() > 2 || (Parts[0].IsEmpty() && (Parts.Num() == 1 || Parts[1].IsEmpty())))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			FDnd5eTooltipContent Value;
			Value.SourceFormat = TEXT("5etools");
			Value.SourceReference = Token;
			Value.Tooltip = Parts.Num() == 2 && !Parts[1].IsEmpty() ? TEXT("Original: ") + Parts[1] : TEXT("Homebrew addition");
			const FString Label = Parts[0].IsEmpty() ? TEXT("Removed text: ") + Parts[1] : Parts[0];
			if (!ReadInlines(Label, Pointer, Value.Display, State, Depth + 1)) { return false; }
			AppendDestination(Dnd5e::Content::Inline::Tooltip, MoveTemp(Value), Pointer, Inlines, State);
			return true;
		}
  if (Tag==TEXT("tip"))
  {
   Handled=true;if (Parts.Num()!=2||Parts[0].IsEmpty()||Parts[1].IsEmpty()) { UnsupportedInline(Token,Pointer,Inlines,State);return true; }
   FDnd5eTooltipContent T;T.Tooltip=Parts[1];T.SourceFormat=TEXT("5etools");T.SourceReference=Token;
   if (!ReadInlines(Parts[0],Pointer,T.Display,State,Depth+1)) { return false; }
   AppendDestination(Dnd5e::Content::Inline::Tooltip,MoveTemp(T),Pointer,Inlines,State);return true;
  }
  if (Tag==TEXT("5etools"))
  {
   Handled=true;
   if (Parts.Num()<2||Parts.Num()>3||Parts[0].IsEmpty()||!Dnd5eMedia::IsDatasetRelativePath(Parts[1])||!Parts[1].EndsWith(TEXT(".html"),ESearchCase::CaseSensitive)||Parts[1].Contains(TEXT("?"))||Parts[1].Contains(TEXT("#"))) { UnsupportedInline(Token,Pointer,Inlines,State);return true; }
   FDnd5ePageLinkContent Link;Link.Page=Parts[1];Link.Fragment=Parts.Num()>2?Parts[2]:FString{};
   if (!Link.Fragment.IsEmpty()&&(!IsValidIdentityText(Link.Fragment)||Link.Fragment.Len()>8192)) { UnsupportedInline(Token,Pointer,Inlines,State);return true; }
   Link.SourceFormat=TEXT("5etools");Link.SourceReference=Token;
   if (!ReadInlines(Parts[0],Pointer,Link.Display,State,Depth+1)) { return false; }
   AppendDestination(Dnd5e::Content::Inline::PageLink,MoveTemp(Link),Pointer,Inlines,State);return true;
  }
		const bool Book = Tag.Equals(TEXT("book"), ESearchCase::CaseSensitive);
		const bool Adventure = Tag.Equals(TEXT("adventure"), ESearchCase::CaseSensitive);
		const bool Quick = Tag.Equals(TEXT("quickref"), ESearchCase::CaseSensitive);
		const bool Filter = Tag.Equals(TEXT("filter"), ESearchCase::CaseSensitive);
		Handled = Book || Adventure || Quick || Filter; if (!Handled) { return true; }
		auto Unsupported = [&]() { UnsupportedInline(Token, Pointer, Inlines, State); return true; };
		if (Book || Adventure)
		{
			if (Parts.Num() < 2 || Parts.Num() > 5 || !IsValidIdentityText(Parts[1].TrimStartAndEnd())) { return Unsupported(); }
			FDnd5eDocumentLinkContent Value; Value.DocumentId = Parts[1].TrimStartAndEnd();
			Value.DocumentKind = Book ? Dnd5e::Document::Kind::Book : Dnd5e::Document::Kind::Adventure;
			if (!OptionalIndex(Parts, 2, Value.bHasChapter, Value.ChapterIndex) || !OptionalIndex(Parts, 4, Value.bHasNamedSectionIndex, Value.NamedSectionIndex)) { return Unsupported(); }
			Value.SectionName = Parts.Num() > 3 ? Parts[3].TrimStartAndEnd() : FString{};
			Value.SourceFormat = TEXT("5etools"); Value.SourceReference = Token;
			if (!ReadInlines(Parts[0], Pointer, Value.Display, State, Depth + 1)) { return false; }
			AppendDestination(Dnd5e::Content::Inline::DocumentLink, MoveTemp(Value), Pointer, Inlines, State); return true;
		}
		if (Quick)
		{
			if (Parts.IsEmpty() || Parts.Num() > 5 || !IsValidIdentityText(Parts[0].TrimStartAndEnd())) { return Unsupported(); }
			FDnd5eQuickReferenceContent Value; Value.Name = Parts[0].TrimStartAndEnd();
			Value.SourceId = Parts.Num() > 1 ? Parts[1].TrimStartAndEnd() : FString{}; Value.bHasSource = !Value.SourceId.IsEmpty();
			if ((Value.bHasSource && !IsValidIdentityText(Value.SourceId)) || !OptionalIndex(Parts, 2, Value.bHasChapter, Value.ChapterIndex)) { return Unsupported(); }
			Value.HeaderLocator = Parts.Num() > 3 ? Parts[3].TrimStartAndEnd() : FString{};
			Value.SourceFormat = TEXT("5etools"); Value.SourceReference = Token;
			if (!ReadInlines(Parts.Num() > 4 && !Parts[4].IsEmpty() ? Parts[4] : Value.Name, Pointer, Value.Display, State, Depth + 1)) { return false; }
			AppendDestination(Dnd5e::Content::Inline::QuickReference, MoveTemp(Value), Pointer, Inlines, State); return true;
		}
		if (Parts.Num() < 3 || !IsValidIdentityText(Parts[1].TrimStartAndEnd())) { return Unsupported(); }
		FDnd5eQueryLinkContent Value; Value.TargetPage = Parts[1].TrimStartAndEnd();
		for (int32 Index = 2; Index < Parts.Num(); ++Index)
		{
			if (Parts[Index].Equals(TEXT("preserve"), ESearchCase::CaseSensitive))
			{
				auto& Flag = Value.Clauses.AddDefaulted_GetRef();
				Flag.Field = TEXT("preserve");
				Flag.SourceClause = Parts[Index];
				continue;
			}
			const int32 Equals = Parts[Index].Find(TEXT("="), ESearchCase::CaseSensitive);
			if (Equals <= 0 || !IsValidIdentityText(Parts[Index].Left(Equals).TrimStartAndEnd())) { return Unsupported(); }
			FDnd5eQueryClause Clause; Clause.Field = Parts[Index].Left(Equals).TrimStartAndEnd();
			Clause.RawValue = Parts[Index].Mid(Equals + 1); Clause.SourceClause = Parts[Index]; Value.Clauses.Add(MoveTemp(Clause));
		}
		for (int32 Index = 0; Index < Value.Clauses.Num(); ++Index) { if (!ConsumeContentBudget(Pointer, State)) { return false; } }
		Value.SourceFormat = TEXT("5etools"); Value.SourceReference = Token;
		if (!ReadInlines(Parts[0], Pointer, Value.Display, State, Depth + 1)) { return false; }
		AppendDestination(Dnd5e::Content::Inline::QueryLink, MoveTemp(Value), Pointer, Inlines, State); return true;
	}
}
