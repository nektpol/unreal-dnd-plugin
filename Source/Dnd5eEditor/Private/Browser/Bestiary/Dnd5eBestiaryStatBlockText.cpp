// Developed by Neko Creative Technologies

#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Bestiary/Dnd5eCreature.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"


namespace
{
    using namespace Dnd5eBrowserText;

    void AddText(TArray<FString>& Parts, FString Text)
    {
        if (!Text.IsEmpty()) { Parts.Add(MoveTemp(Text)); }
    }

    void AppendStat(FString& Out, const TCHAR* Label, const FString& Value)
    {
        if (!Value.IsEmpty())
        {
            AppendPreview(Out, FString::Printf(TEXT("%s  %s\n"), Label, *Value));
        }
    }

    struct FStyledPreview
    {
        FString Plain;
        FString Markup;

        void Append(const FString& Text, const TCHAR* Style = nullptr)
        {
            const int32 Remaining = MaxPreviewChars - Plain.Len();
            if (Text.IsEmpty() || Remaining <= 0) { return; }

            const FString Part = Text.Left(Remaining);
            Plain += Part;
            if (Style) { Markup += FString(TEXT("<")) + Style + TEXT(">"); }
            Markup += EscapeRichText(Part);
            if (Style) { Markup += TEXT("</>"); }
        }

        void AppendLookup(const FString& Label, FGameplayTag Category, const FString& Name, const FString& Source,
            const FReferenceLink* LinkReference)
        {
            if (LinkReference && !Label.IsEmpty() && Plain.Len() < MaxPreviewChars)
            {
                FDnd5eReferenceContent Reference;
                Reference.bHasTargetSelector = true;
                Reference.TargetSelector.Category = Category;
                Reference.TargetSelector.Name = Name;
                Reference.TargetSelector.SourceId = Source;
                Reference.TargetSelector.bHasSource = !Source.IsEmpty();
                Reference.SourceFormat = TEXT("5etools");
                if (const auto Index = (*LinkReference)(Reference); Index.IsSet())
                {
                    const FString Part = Label.Left(MaxPreviewChars - Plain.Len());
                    Plain += Part;
                    Markup += FString::Printf(TEXT("<a id=\"dnd5e-reference\" target=\"%d\">%s</>"), Index.GetValue(), *EscapeRichText(Part));
                    return;
                }
            }
            Append(Label);
        }

        void AppendFragment(const FStyledPreview& Fragment)
        {
            if (Fragment.Plain.Len() > MaxPreviewChars - Plain.Len()) { Append(Fragment.Plain); return; }
            Plain += Fragment.Plain;
            Markup += Fragment.Markup;
        }

        FText MakeMarkupText() const
        {
            FString Text = Markup.TrimStartAndEnd();
            if (Plain.Len() >= MaxPreviewChars)
            {
                Text += TEXT("\n[Preview shortened. See typed details.]");
            }
            return FText::FromString(MoveTemp(Text));
        }
    };

    void AppendStat(FStyledPreview& Out, const TCHAR* Label, const FString& Value)
    {
        if (Value.IsEmpty()) { return; }

        Out.Append(FString(Label), TEXT("StatLabel"));
        Out.Append(TEXT("  ") + Value + TEXT("\n"));
    }

    FString TagLabel(const FGameplayTag& Tag)
    {
        if (!Tag.IsValid()) { return {}; }
        const FString Name = Tag.ToString();
        int32 Dot = INDEX_NONE;
        Name.FindLastChar(TEXT('.'), Dot);
        return FName::NameToDisplayString(Name.Mid(Dot + 1), false);
    }

    FString AlignmentCodeLabel(const FString& Code)
    {
        if (Code == TEXT("L")) { return TEXT("lawful"); }
        if (Code == TEXT("C")) { return TEXT("chaotic"); }
        if (Code == TEXT("N")) { return TEXT("neutral"); }
        if (Code == TEXT("G")) { return TEXT("good"); }
        if (Code == TEXT("E")) { return TEXT("evil"); }
        if (Code == TEXT("U")) { return TEXT("unaligned"); }
        if (Code == TEXT("A")) { return TEXT("any alignment"); }
        return Code;
    }

    FString FormatAlignmentCodes(const TArray<FString>& Codes)
    {
        if (Codes.Num() > 2)
        {
            TArray<FString> SortedCodes = Codes;
            SortedCodes.Sort();
            const FString Key = FString::Join(SortedCodes, TEXT(","));
            if (Key == TEXT("N,NX,NY")) { return TEXT("any neutral alignment"); }
            if (Key == TEXT("C,E,L,NX,NY")) { return TEXT("any non-good alignment"); }
            if (Key == TEXT("C,G,L,NX,NY")) { return TEXT("any non-evil alignment"); }
            if (Key == TEXT("C,E,G,NX,NY")) { return TEXT("any non-lawful alignment"); }
            if (Key == TEXT("E,G,L,NX,NY")) { return TEXT("any non-chaotic alignment"); }
            if (Key == TEXT("C,E,G,NY")) { return TEXT("any chaotic alignment"); }
            if (Key == TEXT("C,E,L,NX")) { return TEXT("any evil alignment"); }
            if (Key == TEXT("E,G,L,NY")) { return TEXT("any lawful alignment"); }
            if (Key == TEXT("C,G,L,NX")) { return TEXT("any good alignment"); }
        }

        TArray<FString> Labels;
        for (const FString& Code : Codes) { AddText(Labels, AlignmentCodeLabel(Code)); }
        return FString::Join(Labels, TEXT(" "));
    }

    FString FormatAlignment(const FDnd5eCreature& Creature)
    {
        if (!Creature.AlignmentOptions.IsEmpty())
        {
            TArray<FString> Options;
            for (const FDnd5eCreatureAlignmentOption& Option : Creature.AlignmentOptions)
            {
                TArray<FString> Labels;
                AddText(Labels, FormatAlignmentCodes(Option.Codes));
                AddText(Labels, Option.Special);
                AddText(Labels, Option.Note);
                if (Option.bHasChance) { Labels.Add(FString::Printf(TEXT("(%d%%)"), Option.ChancePercent)); }
                AddText(Options, FString::Join(Labels, TEXT(" ")));
            }
            return FString::Join(Options, TEXT(" or "));
        }

        TArray<FGameplayTag> Tags;
        Creature.Alignment.GetGameplayTagArray(Tags);
        TArray<FString> Labels;
        for (const FGameplayTag& Tag : Tags) { AddText(Labels, TagLabel(Tag).ToLower()); }
        return FString::Join(Labels, TEXT(" "));
    }

    FString FormatClassification(const FDnd5eCreature& Creature)
    {
        TArray<FString> Sizes;
        for (EDnd5eSize Size : Creature.Sizes)
        {
            if (Size == EDnd5eSize::Unspecified) { continue; }
            AddText(Sizes, StaticEnum<EDnd5eSize>()->GetDisplayNameTextByValue(static_cast<int64>(Size)).ToString());
        }

        TArray<FString> Types;
        AddText(Types, TagLabel(Creature.CreatureType).ToLower());
        for (const FGameplayTag& Choice : Creature.CreatureTypeChoices)
        {
            const FString Label = TagLabel(Choice).ToLower();
            if (!Label.IsEmpty()) { Types.AddUnique(Label); }
        }
        TArray<FString> Classification;
        AddText(Classification, FString::Join(Sizes, TEXT(" or ")) + (Creature.SizeNote.IsEmpty() ? FString() : TEXT(" ") + Creature.SizeNote));
        AddText(Classification, FString::Join(Types, TEXT(" or ")));
        FString Value = FString::Join(Classification, TEXT(" "));

        TArray<FString> Subtypes;
        for (const FDnd5eCreatureSubtype& Subtype : Creature.CreatureSubtypes)
        {
            const FString Prefix = Subtype.bPrefixHidden || Subtype.Prefix.IsEmpty() ? FString() : Subtype.Prefix + TEXT(" ");
            AddText(Subtypes, Prefix + Subtype.Name);
        }
        if (!Subtypes.IsEmpty())
        {
            if (!Value.IsEmpty()) { Value += TEXT(" "); }
            Value += TEXT("(") + FString::Join(Subtypes, TEXT(", ")) + TEXT(")");
        }

        const FString Alignment = Creature.AlignmentPrefix + FormatAlignment(Creature);
        if (Value.IsEmpty()) { return Alignment; }
        if (!Alignment.IsEmpty()) { Value += TEXT(", ") + Alignment; }
        return Value;
    }

    FStyledPreview FormatArmorClass(const TArray<FDnd5eCreatureArmorClass>& ArmorClasses, const FReferenceLink* Links)
    {
        FStyledPreview Values;
        for (const FDnd5eCreatureArmorClass& Armor : ArmorClasses)
        {
            FStyledPreview Value;
            if (Armor.bHasValue) { Value.Append(FString::FromInt(Armor.Value)); }
            if (!Armor.Sources.IsEmpty())
            {
                if (!Value.Plain.IsEmpty()) { Value.Append(TEXT(" ")); }
                Value.Append(TEXT("("));
                AppendRichDescription(Armor.Sources, Value.Plain, Value.Markup, Links);
                Value.Append(TEXT(")"));
            }
            for (const auto* Inlines : { &Armor.Special, &Armor.Condition })
            {
                if (Inlines->IsEmpty()) { continue; }
                if (!Value.Plain.IsEmpty()) { Value.Append(TEXT(" ")); }
                AppendRichInlines(*Inlines, Value.Plain, Value.Markup, Links);
            }
            if (Value.Plain.IsEmpty()) { continue; }
            if (!Values.Plain.IsEmpty()) { Values.Append(TEXT(", ")); }
            if (Armor.bWrapInParentheses) { Values.Append(TEXT("(")); }
            Values.AppendFragment(Value);
            if (Armor.bWrapInParentheses) { Values.Append(TEXT(")")); }
        }
        return Values;
    }

    FString FormatHitPoints(const FDnd5eCreatureHitPoints& HitPoints)
    {
        TArray<FString> Parts;
        if (HitPoints.bHasAverage) { Parts.Add(FString::FromInt(HitPoints.Average)); }
        if (!HitPoints.Formula.Expression.IsEmpty())
        {
            Parts.Add(Parts.IsEmpty() ? HitPoints.Formula.Expression : TEXT("(") + HitPoints.Formula.Expression + TEXT(")"));
        }
        AddText(Parts, FormatInlines(HitPoints.Special));
        return FString::Join(Parts, TEXT(" "));
    }

    FString MovementLabel(EDnd5eCreatureMovementMode Mode)
    {
        return StaticEnum<EDnd5eCreatureMovementMode>()->GetDisplayNameTextByValue(static_cast<int64>(Mode)).ToString().ToLower();
    }

    FString FormatSpeed(const FDnd5eCreatureSpeed& Speed)
    {
        TArray<FString> Parts;
        if (Speed.Mode != EDnd5eCreatureMovementMode::Walk) { AddText(Parts, MovementLabel(Speed.Mode)); }
        AddText(Parts, FormatDistance(Speed.Distance));
        AddText(Parts, FormatInlines(Speed.Condition));
        return FString::Join(Parts, TEXT(" "));
    }

    FString FormatMovement(const FDnd5eCreatureMovement& Movement)
    {
        TArray<FString> Values;
        for (const FDnd5eCreatureSpeed& Speed : Movement.Speeds) { AddText(Values, FormatSpeed(Speed)); }
        for (const FDnd5eCreatureSpeed& Speed : Movement.AlternateSpeeds)
        {
            const FString Alternate = FormatSpeed(Speed);
            if (!Alternate.IsEmpty()) { Values.Add(TEXT("alternate ") + Alternate); }
        }
        if (!Movement.ChoiceModes.IsEmpty())
        {
            TArray<FString> Modes;
            for (EDnd5eCreatureMovementMode Mode : Movement.ChoiceModes) { AddText(Modes, MovementLabel(Mode)); }
            TArray<FString> Parts{FString::Join(Modes, TEXT(" or "))};
            AddText(Parts, FormatDistance(Movement.ChoiceDistance));
            AddText(Parts, FormatInlines(Movement.ChoiceNote));
            Values.Add(FString::Join(Parts, TEXT(" ")));
        }
        if (Movement.bCanHover) { Values.Add(TEXT("hover")); }
        return FString::Join(Values, TEXT(", "));
    }

    FString SignedBonus(int32 Bonus)
    {
        return FString::Printf(TEXT("%+d"), Bonus);
    }

    FString FormatAbilityScore(int32 Score)
    {
        const int64 Difference = static_cast<int64>(Score) - 10;
        const int32 Modifier = static_cast<int32>((Difference - (Difference < 0 ? 1 : 0)) / 2);
        return FString::Printf(TEXT("%d (%s)"), Score, *SignedBonus(Modifier));
    }

    FString FormatBonus(bool bHasNumericBonus, int32 Bonus, const FString& Expression)
    {
        return bHasNumericBonus ? SignedBonus(Bonus) : Expression;
    }

    FString FormatSavingThrows(const TArray<FDnd5eCreatureSavingThrowBonus>& SavingThrows)
    {
        TArray<FString> Values;
        for (const FDnd5eCreatureSavingThrowBonus& Save : SavingThrows)
        {
            Values.Add(TagLabel(Save.Ability) + TEXT(" ") + FormatBonus(Save.bHasNumericBonus, Save.Bonus, Save.BonusExpression));
        }
        return FString::Join(Values, TEXT(", "));
    }

    void AppendStyledStat(FStyledPreview& Out, const TCHAR* Label, const FStyledPreview& Value)
    {
        if (Value.Plain.IsEmpty()) { return; }
        Out.Append(Label, TEXT("StatLabel"));
        Out.Append(TEXT("  "));
        Out.AppendFragment(Value);
        Out.Append(TEXT("\n"));
    }

    void AppendSkill(FStyledPreview& Out, const FDnd5eCreatureSkillBonus& Skill, const FString& Source, const FReferenceLink* Links)
    {
        const FString Name = FName::NameToDisplayString(Skill.Skill, false);
        Out.AppendLookup(Name, Dnd5e::Category::Skill, Name, Source, Links);
        Out.Append(TEXT(" "));
        Out.Append(FormatBonus(Skill.bHasNumericBonus, Skill.Bonus, Skill.BonusExpression), TEXT("StatValue"));
    }

    FStyledPreview FormatSkills(const FDnd5eCreature& Creature, const FString& Source, const FReferenceLink* Links)
    {
        FStyledPreview Result;
        for (const auto& Skill : Creature.Skills)
        {
            if (!Result.Plain.IsEmpty()) { Result.Append(TEXT(", ")); }
            AppendSkill(Result, Skill, Source, Links);
        }
        for (const auto& Choice : Creature.SkillChoices)
        {
            if (Choice.Options.IsEmpty()) { continue; }
            if (!Result.Plain.IsEmpty()) { Result.Append(TEXT(", ")); }
            Result.Append(TEXT("one of: "));
            for (int32 Index = 0; Index < Choice.Options.Num(); ++Index)
            {
                if (Index > 0) { Result.Append(TEXT(" or ")); }
                AppendSkill(Result, Choice.Options[Index], Source, Links);
            }
        }
        return Result;
    }

    FStyledPreview FormatDefenseList(const FDnd5eCreatureDefenseList& List, const FReferenceLink* Links = nullptr,
        const FString& Source = {}, bool bLinkConditions = false)
    {
        // The reader emits parents before their children. Walk backward so nested notes stay in order.
        TArray<TArray<FStyledPreview>> Children;
        Children.SetNum(List.Entries.Num());
        TArray<FStyledPreview> Roots;
        for (int32 Index = List.Entries.Num() - 1; Index >= 0; --Index)
        {
            const auto& Entry = List.Entries[Index];
            FStyledPreview Value;
            const auto Separate = [&Value] { if (!Value.Plain.IsEmpty()) { Value.Append(TEXT(" ")); } };
            const auto AppendNote = [&](const TArray<FDnd5eInlineContent>& Inlines)
            {
                if (FormatInlines(Inlines).IsEmpty()) { return; }
                Separate();
                if (Links) { AppendRichInlines(Inlines, Value.Plain, Value.Markup, Links); }
                else { Value.Append(FormatInlines(Inlines)); }
            };
            AppendNote(Entry.PreNote);
            if (Entry.Kind == EDnd5eCreatureDefenseEntryKind::Type)
            {
                const FString Token = Entry.SourceToken.IsEmpty() ? TagLabel(Entry.TypeTag).ToLower() : Entry.SourceToken;
                if (!Token.IsEmpty())
                {
                    Separate();
                    if (bLinkConditions) { Value.AppendLookup(Token, Dnd5e::Category::Condition, Token, Source, Links); }
                    else { Value.Append(Token); }
                }
            }
            AppendNote(Entry.Special);
            if (!Children[Index].IsEmpty()) { Separate(); }
            for (int32 Child = Children[Index].Num() - 1; Child >= 0; --Child)
            {
                if (Child < Children[Index].Num() - 1) { Value.Append(TEXT(", ")); }
                Value.AppendFragment(Children[Index][Child]);
            }
            AppendNote(Entry.Note);
            if (Value.Plain.IsEmpty()) { continue; }
            if (Entry.ParentIndex >= 0 && Entry.ParentIndex < Index) { Children[Entry.ParentIndex].Add(MoveTemp(Value)); }
            else { Roots.Add(MoveTemp(Value)); }
        }
        FStyledPreview Result;
        for (int32 Index = Roots.Num() - 1; Index >= 0; --Index)
        {
            if (!Result.Plain.IsEmpty()) { Result.Append(TEXT("; ")); }
            Result.AppendFragment(Roots[Index]);
        }
        return Result;
    }

    int32 StandardChallengeInteger(const FString& Cr)
    {
        if (Cr.IsEmpty() || Cr.Len() > 2) { return INDEX_NONE; }
        for (TCHAR Character : Cr)
        {
            if (Character < TEXT('0') || Character > TEXT('9')) { return INDEX_NONE; }
        }
        const int32 Value = FCString::Atoi(*Cr);
        return Value <= 30 && Cr == FString::FromInt(Value) ? Value : INDEX_NONE;
    }

    bool IsFractionalChallenge(const FString& Cr)
    {
        return Cr == TEXT("1/8") || Cr == TEXT("1/4") || Cr == TEXT("1/2");
    }

    int32 DefaultChallengeXp(const FString& Cr)
    {
        if (Cr == TEXT("1/8")) { return 25; }
        if (Cr == TEXT("1/4")) { return 50; }
        if (Cr == TEXT("1/2")) { return 100; }

        static constexpr int32 XpByCr[] = {
            10, 200, 450, 700, 1100, 1800, 2300, 2900, 3900, 5000,
            5900, 7200, 8400, 10000, 11500, 13000, 15000, 18000, 20000,
            22000, 25000, 33000, 41000, 50000, 62000, 75000, 90000,
            105000, 120000, 135000, 155000
        };
        const int32 Value = StandardChallengeInteger(Cr);
        return Value == INDEX_NONE ? INDEX_NONE : XpByCr[Value];
    }

    FString FormatProficiency(const FDnd5eCreature& Creature)
    {
        if (!Creature.ProficiencyNote.IsEmpty()) { return Creature.ProficiencyNote; }

        const FString& Cr = Creature.ChallengeRating.Base;
        if (IsFractionalChallenge(Cr)) { return TEXT("+2"); }
        const int32 Value = StandardChallengeInteger(Cr);
        return Value == INDEX_NONE ? FString() : FString::Printf(TEXT("+%d"), Value < 5 ? 2 : (Value + 3) / 4 + 1);
    }

    FString FormatInitiative(const FDnd5eCreature& Creature)
    {
        const auto& Initiative = Creature.Initiative;
        if (Initiative.Presence != EDnd5eValuePresence::Present) { return FString(); }
        if (!Initiative.bHasBonus && !Creature.AbilityScores.bHasScores) { return TEXT("Requires Dexterity score"); }
        const int32 Cr = StandardChallengeInteger(Creature.ChallengeRating.Base);
        const int32 Pb = IsFractionalChallenge(Creature.ChallengeRating.Base) ? 2 : Cr == INDEX_NONE ? 0 : (Cr < 5 ? 2 : (Cr + 3) / 4 + 1);
        if (!Initiative.bHasBonus && Initiative.ProficiencyMultiplier && !Pb)
        {
            return FString::Printf(TEXT("Dexterity modifier + %d x Proficiency Bonus"), Initiative.ProficiencyMultiplier);
        }
        const int64 Bonus = Initiative.bHasBonus ? Initiative.Bonus :
            FMath::FloorToInt((Creature.AbilityScores.Dexterity - 10) / 2.0) + static_cast<int64>(Initiative.ProficiencyMultiplier) * Pb;
        const int32 Advantage = Initiative.Advantage == EDnd5eCreatureInitiativeAdvantage::Advantage ? 5 :
            Initiative.Advantage == EDnd5eCreatureInitiativeAdvantage::Disadvantage ? -5 : 0;
        const FString Note = Advantage > 0 ? TEXT(", advantage") : Advantage < 0 ? TEXT(", disadvantage") : TEXT("");
        return FString::Printf(TEXT("%+lld (passive %lld%s)"), static_cast<long long>(Bonus),
            static_cast<long long>(10 + Bonus + Advantage), *Note);
    }

    FString FormatCitations(const TArray<FDnd5eRecordProvenance>& Citations)
    {
        TArray<FString> Labels;
        for (const auto& Origin : Citations)
        {
            FDnd5eRecordHeader Header;
            Header.Provenance.Add(Origin);
            Labels.Add(Dnd5eBrowserText::FormatSource(Header).ToString());
        }
        return FString::Join(Labels, TEXT(", "));
    }

    FString FormatChallenge(const FDnd5eCreatureChallengeRating& Rating)
    {
        TArray<FString> Parts;
        FString Base = Rating.Base;
        const int32 BaseXp = Rating.bHasXp ? Rating.Xp : DefaultChallengeXp(Rating.Base);
        if (BaseXp != INDEX_NONE)
        {
            if (!Base.IsEmpty()) { Base += TEXT(" "); }
            Base += FString::Printf(TEXT("(%d XP)"), BaseXp);
        }
        AddText(Parts, MoveTemp(Base));
        if (!Rating.Lair.IsEmpty() || Rating.bHasLairXp)
        {
            FString Lair = TEXT("lair");
            if (!Rating.Lair.IsEmpty()) { Lair += TEXT(" ") + Rating.Lair; }
            const int32 LairXp = Rating.bHasLairXp ? Rating.LairXp : DefaultChallengeXp(Rating.Lair);
            if (LairXp != INDEX_NONE) { Lair += FString::Printf(TEXT(" (%d XP)"), LairXp); }
            Parts.Add(MoveTemp(Lair));
        }
        if (!Rating.Coven.IsEmpty()) { Parts.Add(TEXT("coven ") + Rating.Coven); }
        return FString::Join(Parts, TEXT(", "));
    }

    FString SpellListLabel(const FDnd5eCreatureSpellcastingList& List)
    {
        if (List.Level == 0) { return TEXT("Cantrips"); }
        if (List.Level > 0)
        {
            FString Label = List.LowerLevel == INDEX_NONE
                ? FString::Printf(TEXT("Level %d"), List.Level)
                : FString::Printf(TEXT("Levels %d-%d"), List.LowerLevel, List.Level);
            if (List.Slots != INDEX_NONE) { Label += FString::Printf(TEXT(" (%d slots)"), List.Slots); }
            return Label;
        }
        if (List.Group == TEXT("will")) { return TEXT("At will"); }

        FString Group = FName::NameToDisplayString(List.Group, false);
        if (List.Group == TEXT("restLong")) { Group = TEXT("Long rest"); }
        if (List.UseCount == INDEX_NONE) { return Group; }
        return FString::Printf(TEXT("%s (%d%s)"), *Group, List.UseCount, List.bEach ? TEXT(" each") : TEXT(""));
    }

    void AppendSpellcasting(FStyledPreview& Out, const TArray<FDnd5eCreatureSpellcasting>& Blocks, const FReferenceLink* LinkReference)
    {
        for (const FDnd5eCreatureSpellcasting& Block : Blocks)
        {
            if (Out.Plain.Len() >= MaxPreviewChars) { break; }
            Out.Append(TEXT("\n"));
            FString Name = Block.NameContent.IsEmpty() ? Block.Name : FormatInlines(Block.NameContent);
            if (Name.IsEmpty()) { Name = TEXT("Spellcasting"); }
            Out.Append(Name, TEXT("EntryName"));
            Out.Append(TEXT("\n"));
            AppendRichDescription(Block.Header, Out.Plain, Out.Markup, LinkReference);
            AppendStat(Out, TEXT("Spellcasting ability"), Block.Ability);
            FStyledPreview Charges;
            AppendRichInlines(Block.ChargesItem, Charges.Plain, Charges.Markup, LinkReference);
            AppendStyledStat(Out, TEXT("Charges item"), Charges);
            for (const FDnd5eCreatureSpellcastingList& List : Block.Lists)
            {
                if (Block.HiddenGroups.Contains(List.Group)) { continue; }
                bool bHasSpells = false;
                for (const FDnd5eCreatureSpellcastingEntry& Spell : List.Spells)
                {
                    if (Spell.bHidden || FormatInlines(Spell.Content).IsEmpty()) { continue; }
                    if (bHasSpells) { Out.Append(TEXT(", ")); }
                    else
                    {
                        Out.Append(SpellListLabel(List), TEXT("StatLabel"));
                        Out.Append(TEXT("  "));
                        bHasSpells = true;
                    }
                    AppendRichInlines(Spell.Content, Out.Plain, Out.Markup, LinkReference);
                }
                if (bHasSpells) { Out.Append(TEXT("\n")); }
            }
            AppendRichDescription(Block.Footer, Out.Plain, Out.Markup, LinkReference);
        }
    }

    void AddSection(Dnd5eBestiaryStatBlockText::FStatBlock& Card, const TCHAR* Heading, FStyledPreview Body)
    {
        if (Body.Plain.IsEmpty()) { return; }
        const FText Markup = Body.MakeMarkupText();
        Card.Sections.Add({FText::FromString(Heading), FinishPreview(MoveTemp(Body.Plain)), Markup});
    }

    void AddEntrySection(Dnd5eBestiaryStatBlockText::FStatBlock& Card, const TCHAR* Heading,
        const TArray<FDnd5eCreatureEntry>& Entries, const FReferenceLink* LinkReference, const TArray<FDnd5eContentBlock>* Header = nullptr,
        const FString& Tail = FString(), const FString& Note = FString())
    {
        FStyledPreview Body;
        if (!Note.IsEmpty()) { Body.Append(Note); Body.Append(TEXT("\n")); }
        if (Header) { AppendRichDescription(*Header, Body.Plain, Body.Markup, LinkReference); }
        for (const FDnd5eCreatureEntry& Entry : Entries)
        {
            if (Body.Plain.Len() >= MaxPreviewChars) { break; }
            if (!Entry.Name.IsEmpty())
            {
                if (Entry.NameContent.IsEmpty()) { Body.Append(Entry.Name, TEXT("EntryName")); }
                else
                {
                    FStyledPreview Name;
                    AppendRichInlines(Entry.NameContent, Name.Plain, Name.Markup, LinkReference);
                    if (Name.Markup.Contains(TEXT("<a id=\"dnd5e-reference\"")))
                    {
                        if (Body.Plain.Len() + Name.Plain.Len() <= MaxPreviewChars)
                        { Body.Plain += Name.Plain; Body.Markup += Name.Markup; }
                    }
                    else { Body.Append(Name.Plain, TEXT("EntryName")); }
                }
                if (!Entry.Entries.IsEmpty())
                {
                    const bool bHasPunctuation = Entry.Name.EndsWith(TEXT(".")) ||
                        Entry.Name.EndsWith(TEXT("!")) || Entry.Name.EndsWith(TEXT("?"));
                    Body.Append(bHasPunctuation ? TEXT(" ") : TEXT(". "));
                }
            }
            if (!Entry.Entries.IsEmpty()) { AppendRichDescription(Entry.Entries, Body.Plain, Body.Markup, LinkReference); }
            else if (!Entry.Name.IsEmpty()) { Body.Append(TEXT("\n")); }
        }
        Body.Append(Tail);
        AddSection(Card, Heading, MoveTemp(Body));
    }

    FStyledPreview FormatCreatureGear(const TArray<FDnd5eCreatureGearEntry>& Gear, const FReferenceLink* Links)
    {
        FStyledPreview Result;
        for (const auto& Entry : Gear)
        {
            if (!Result.Plain.IsEmpty()) { Result.Append(TEXT(", ")); }
            if (Entry.Quantity != 1) { Result.Append(FString::Printf(TEXT("%d x "), Entry.Quantity)); }
            Result.AppendLookup(Entry.DisplayName.IsEmpty() ? Entry.ItemName : Entry.DisplayName,
                Dnd5e::Category::Item, Entry.ItemName, Entry.SourceId, Links);
            Result.Append(FString::Printf(TEXT(" (%s)"), *Entry.SourceId));
        }
        return Result;
    }

    FStyledPreview FormatItemReferences(const TArray<FString>& Items, const FReferenceLink* Links)
    {
        FStyledPreview Result;
        for (const FString& Item : Items)
        {
            if (!Result.Plain.IsEmpty()) { Result.Append(TEXT(", ")); }
            FString Name = Item;
            FString Source;
            Item.Split(TEXT("|"), &Name, &Source);
            Result.AppendLookup(Name, Dnd5e::Category::Item, Name, Source, Links);
            if (!Source.IsEmpty()) { Result.Append(TEXT("|") + Source); }
        }
        return Result;
    }

    FStyledPreview FormatRuleNames(const TArray<FString>& Values, FGameplayTag Category, const FString& Source,
        const FReferenceLink* Links, TConstArrayView<const TCHAR*> Separators)
    {
        FStyledPreview Result;
        for (const FString& Value : Values)
        {
            if (!Result.Plain.IsEmpty()) { Result.Append(TEXT(", ")); }
            int32 End = Value.Len();
            for (const TCHAR* Separator : Separators)
            {
                const int32 At = Value.Find(Separator, ESearchCase::IgnoreCase);
                if (At > 0) { End = FMath::Min(End, At); }
            }
            const FString Name = Value.Left(End);
            Result.AppendLookup(Name, Category, Name, Source, Links);
            Result.Append(Value.Mid(End));
        }
        return Result;
    }

    void AddCreatureVariantSections(Dnd5eBestiaryStatBlockText::FStatBlock& Card,
        const TArray<FDnd5eCreatureVariant>& Variants, const FReferenceLink* LinkReference)
    {
        for (const FDnd5eCreatureVariant& Variant : Variants)
        {
            FStyledPreview Body;
            FDnd5eRecordHeader CitationHeader;
            CitationHeader.Provenance.Add(Variant.Origin);
            const FString Citation = Dnd5eBrowserText::FormatSource(CitationHeader).ToString();
            if (!Citation.IsEmpty())
            {
                Body.Append(Citation);
                Body.Append(TEXT("\n"));
            }
            AppendRichDescription(Variant.Entries, Body.Plain, Body.Markup, LinkReference);
            const FString Title = TEXT("Variant — ") + Variant.Name;
            AddSection(Card, *Title, MoveTemp(Body));
        }
    }

    void AddLegendaryGroupSections(Dnd5eBestiaryStatBlockText::FStatBlock& Card, const FDnd5eCreatureLegendaryGroup& Group, const FReferenceLink* LinkReference)
    {
        if (Group.Name.IsEmpty()) { return; }

        if (!Group.bHasDefinition)
        {
            FStyledPreview Preview;
            Preview.Append(FString::Printf(TEXT("%s | %s. Shared rules are unavailable in this dataset."),
                *Group.Name, *Group.SourceId));
            AddSection(Card, TEXT("Shared Legendary Rules"), MoveTemp(Preview));
            return;
        }

        const auto AddGroupBlocks = [&Card, LinkReference](const TCHAR* Heading, const TArray<FDnd5eContentBlock>& Blocks)
        {
            FStyledPreview Preview;
            AppendRichDescription(Blocks, Preview.Plain, Preview.Markup, LinkReference);
            AddSection(Card, Heading, MoveTemp(Preview));
        };
        AddGroupBlocks(TEXT("Lair Actions"), Group.LairActions);
        AddGroupBlocks(TEXT("Regional Effects"), Group.RegionalEffects);
        AddGroupBlocks(TEXT("Mythic Encounter"), Group.MythicEncounter);
    }
}

FString Dnd5eBestiaryStatBlockText::FormatDefenses(const FDnd5eCreatureDefenseList& List)
{
    return FormatDefenseList(List).Plain;
}

Dnd5eBestiaryStatBlockText::FStatBlock Dnd5eBestiaryStatBlockText::Build(const FDnd5eCreature& Creature, const Dnd5eBestiaryReferences::FCatalogs& Catalogs)
{
    using namespace Dnd5eBrowserText;

    FStatBlock Card;
    const bool bHasCatalogs = Catalogs.Spells || Catalogs.Items || Catalogs.Creatures || Catalogs.Rules;
    const FReferenceLink LinkReference = [&](const FDnd5eReferenceContent& Reference) -> TOptional<int32>
    {
        const auto Id = Dnd5eBestiaryReferences::Resolve(Catalogs, Creature.Header.RecordId.DatasetNamespace, Reference);
        return Id.IsSet() ? TOptional<int32>(Card.Links.AddUnique(Id.GetValue())) : TOptional<int32>{};
    };
    const FReferenceLink* Links = bHasCatalogs ? &LinkReference : nullptr;
    Card.Classification = FText::FromString(FormatClassification(Creature));

    FStyledPreview Vitals;
    AppendStyledStat(Vitals, TEXT("Armor Class"), FormatArmorClass(Creature.ArmorClasses, Links));
    AppendStat(Vitals, TEXT("Hit Points"), FormatHitPoints(Creature.HitPoints));
    AppendStat(Vitals, TEXT("Speed"), FormatMovement(Creature.Movement));
    AppendStat(Vitals, TEXT("Initiative"), FormatInitiative(Creature));
    Card.VitalsMarkup = Vitals.MakeMarkupText();
    if (!Vitals.Plain.IsEmpty()) { Card.Vitals = FinishPreview(MoveTemp(Vitals.Plain)); }

    const auto& Scores = Creature.AbilityScores;
    if (Scores.bHasScores)
    {
        Card.Abilities = {
            {FText::FromString(TEXT("STR")), FText::FromString(FormatAbilityScore(Scores.Strength))},
            {FText::FromString(TEXT("DEX")), FText::FromString(FormatAbilityScore(Scores.Dexterity))},
            {FText::FromString(TEXT("CON")), FText::FromString(FormatAbilityScore(Scores.Constitution))},
            {FText::FromString(TEXT("INT")), FText::FromString(FormatAbilityScore(Scores.Intelligence))},
            {FText::FromString(TEXT("WIS")), FText::FromString(FormatAbilityScore(Scores.Wisdom))},
            {FText::FromString(TEXT("CHA")), FText::FromString(FormatAbilityScore(Scores.Charisma))}
        };
    }

    FStyledPreview Facts;
    AppendStat(Facts, TEXT("Saving Throws"), FormatSavingThrows(Creature.SavingThrows));
    const FString RuleSource = !Creature.Header.Provenance.IsEmpty() && Creature.Header.Provenance[0].SourceId == TEXT("XMM")
        ? TEXT("XPHB") : TEXT("PHB");
    using namespace Dnd5e::Category;
    AppendStyledStat(Facts, TEXT("Skills"), FormatSkills(Creature, RuleSource, Links));
    AppendStyledStat(Facts, TEXT("Damage Vulnerabilities"), FormatDefenseList(Creature.DamageVulnerabilities, Links));
    AppendStyledStat(Facts, TEXT("Damage Resistances"), FormatDefenseList(Creature.DamageResistances, Links));
    AppendStyledStat(Facts, TEXT("Damage Immunities"), FormatDefenseList(Creature.DamageImmunities, Links));
    AppendStyledStat(Facts, TEXT("Condition Immunities"), FormatDefenseList(Creature.ConditionImmunities, Links, RuleSource, true));

    const TCHAR* SenseSeparators[] = { TEXT(" ") };
    auto Senses = FormatRuleNames(Creature.Senses, Sense, RuleSource, Links, SenseSeparators);
    if (Creature.PassivePerceptionPresence == EDnd5eValuePresence::Present)
    {
        if (!Senses.Plain.IsEmpty()) { Senses.Append(TEXT(", ")); }
        Senses.Append(TEXT("passive "));
        Senses.AppendLookup(TEXT("Perception"), Skill, TEXT("Perception"), RuleSource, Links);
        Senses.Append(TEXT(" "));
        Senses.Append(Creature.PassivePerceptionFormula.IsEmpty()
            ? FString::FromInt(Creature.PassivePerception) : Creature.PassivePerceptionFormula, TEXT("StatValue"));
    }
    AppendStyledStat(Facts, TEXT("Senses"), Senses);
    const TCHAR* LanguageSeparators[] = { TEXT(" plus "), TEXT(" ("), TEXT(" but ") };
    AppendStyledStat(Facts, TEXT("Languages"), FormatRuleNames(Creature.Languages, Language, RuleSource, Links, LanguageSeparators));
    AppendStyledStat(Facts, TEXT("Gear"), FormatCreatureGear(Creature.Gear, Links));
    if (Creature.SoundClip.Kind != EDnd5eMediaReferenceKind::Unspecified)
    {
        AppendStat(Facts, TEXT("Pronunciation audio"), Creature.SoundClip.Kind == EDnd5eMediaReferenceKind::ExternalUrl ?
            Creature.SoundClip.Url : Creature.SoundClip.RelativePath);
    }
    AppendStat(Facts, TEXT("Treasure"), FString::Join(Creature.Treasure, TEXT(", ")));
    AppendStat(Facts, TEXT("Groups"), FString::Join(Creature.Groups, TEXT(", ")));
    AppendStat(Facts, TEXT("Aliases"), FString::Join(Creature.Aliases, TEXT(", ")));
    AppendStyledStat(Facts, TEXT("Attached items"), FormatItemReferences(Creature.AttachedItems, Links));
    FStyledPreview SummoningSpell;
    const auto& SummoningReference = Creature.SummonedBySpell;
    FString SummoningName = SummoningReference;
    FString SummoningSource;
    SummoningReference.Split(TEXT("|"), &SummoningName, &SummoningSource);
    SummoningSpell.AppendLookup(SummoningName, Spell, SummoningName, SummoningSource, Links);
    AppendStyledStat(Facts, TEXT("Summoned by spell"), SummoningSpell);
    AppendStat(Facts, TEXT("Summoned by class"), Creature.SummonedByClass);
    if (Creature.bHasLevel) { AppendStat(Facts, TEXT("Level"), FString::FromInt(Creature.Level)); }
    if (Creature.bHasSummonedBySpellLevel) { AppendStat(Facts, TEXT("Summoning spell level"), FString::FromInt(Creature.SummonedBySpellLevel)); }
    if (Creature.bFamiliar) { AppendStat(Facts, TEXT("Familiar"), TEXT("Yes")); }
    Card.FactsMarkup = Facts.MakeMarkupText();

    FStyledPreview Challenge;
    AppendStat(Challenge, TEXT("Challenge"), FormatChallenge(Creature.ChallengeRating));
    Card.ChallengeMarkup = Challenge.MakeMarkupText();
    AppendPreview(Facts.Plain, Challenge.Plain);

    FStyledPreview Proficiency;
    AppendStat(Proficiency, TEXT("Proficiency Bonus"), FormatProficiency(Creature));
    Card.ProficiencyMarkup = Proficiency.MakeMarkupText();
    AppendPreview(Facts.Plain, Proficiency.Plain);
    if (!Facts.Plain.IsEmpty()) { Card.Facts = FinishPreview(MoveTemp(Facts.Plain)); }

    AddEntrySection(Card, TEXT("Traits"), Creature.Traits, Links);
    FStyledPreview Spellcasting;
    AppendSpellcasting(Spellcasting, Creature.Spellcasting, Links);
    AddSection(Card, TEXT("Spellcasting"), MoveTemp(Spellcasting));
    AddEntrySection(Card, TEXT("Actions"), Creature.Actions, Links, nullptr, FString(), Creature.ActionNote);
    AddEntrySection(Card, TEXT("Bonus Actions"), Creature.BonusActions, Links);
    AddEntrySection(Card, TEXT("Reactions"), Creature.Reactions.Entries, Links, &Creature.Reactions.Header, FString(), Creature.ReactionNote);

    FString LegendaryCounts;
    if (Creature.bHasLegendaryActionCount)
    {
        AppendStat(LegendaryCounts, TEXT("Legendary actions"), FString::FromInt(Creature.LegendaryActionCount));
    }
    if (Creature.bHasLegendaryActionCountInLair)
    {
        AppendStat(LegendaryCounts, TEXT("Legendary actions in lair"), FString::FromInt(Creature.LegendaryActionCountInLair));
    }
    AddEntrySection(Card, TEXT("Legendary Actions"), Creature.LegendaryActions.Entries, Links,
        &Creature.LegendaryActions.Header, LegendaryCounts);
    AddEntrySection(Card, TEXT("Mythic Actions"), Creature.MythicActions.Entries, Links, &Creature.MythicActions.Header);
    AddLegendaryGroupSections(Card, Creature.LegendaryGroup, Links);
    AddCreatureVariantSections(Card, Creature.Variants, Links);
    FStyledPreview Environment;
    AppendStat(Environment, TEXT("Environment"), FString::Join(Creature.Environments, TEXT(", ")));
    Card.EnvironmentMarkup = Environment.MakeMarkupText();
    if (!Environment.Plain.IsEmpty()) { Card.Environment = FinishPreview(MoveTemp(Environment.Plain)); }

    FStyledPreview References;
    AppendStat(References, TEXT("Additional sources"), FormatCitations(Creature.AdditionalSources));
    AppendStat(References, TEXT("Other sources"), FormatCitations(Creature.OtherSources));
    TArray<FString> Memberships;
    if (!Creature.Header.Provenance.IsEmpty())
    {
        for (const auto& Membership : Creature.Header.Provenance[0].Memberships)
        {
            if (Membership.Inclusion == EDnd5eSourceInclusion::Included || Membership.Inclusion == EDnd5eSourceInclusion::IncludedWithAlternateName)
            {
                FString Name = Membership.MembershipId;
                if (Name == TEXT("srd")) { Name = TEXT("SRD 5.1"); }
                else if (Name == TEXT("srd52")) { Name = TEXT("SRD 5.2"); }
                else if (Name == TEXT("basicRules")) { Name = TEXT("Basic Rules (2014)"); }
                else if (Name == TEXT("basicRules2024")) { Name = TEXT("Basic Rules (2024)"); }
                if (!Membership.AlternateName.IsEmpty()) { Name += TEXT(" as ") + Membership.AlternateName; }
                Memberships.Add(MoveTemp(Name));
            }
        }
        Card.SourceMetadata = FText::FromString(Creature.SourceRecordJson);
    }
    AppendStat(References, TEXT("Available in"), FString::Join(Memberships, TEXT(", ")));
    AppendStat(References, TEXT("Referenced in"), FString::Join(Creature.ReferenceSources, TEXT(", ")));
    Card.ReferencesMarkup = References.MakeMarkupText();
    if (!References.Plain.IsEmpty()) { Card.References = FinishPreview(MoveTemp(References.Plain)); }
    return Card;
}

FText Dnd5eBestiaryStatBlockText::Format(const FDnd5eCreature& Creature)
{
    using namespace Dnd5eBrowserText;

    const FStatBlock Card = Build(Creature);
    FString Preview;
    if (!Card.Classification.IsEmpty()) { AppendPreview(Preview, Card.Classification.ToString() + TEXT("\n\n")); }
    if (!Card.Vitals.IsEmpty()) { AppendPreview(Preview, Card.Vitals.ToString() + TEXT("\n")); }
    for (int32 Index = 0; Index < Card.Abilities.Num(); ++Index)
    {
        const FAbility& Ability = Card.Abilities[Index];
        AppendPreview(Preview, Ability.Label.ToString() + TEXT(" ") + Ability.Value.ToString());
        AppendPreview(Preview, Index % 3 == 2 ? TEXT("\n") : TEXT("    "));
    }
    if (!Card.Facts.IsEmpty()) { AppendPreview(Preview, Card.Facts.ToString() + TEXT("\n")); }
    for (const FSection& Section : Card.Sections)
    {
        AppendPreview(Preview, TEXT("\n") + Section.Heading.ToString() + TEXT("\n"));
        AppendPreview(Preview, Section.Body.ToString() + TEXT("\n"));
    }
    if (!Card.Environment.IsEmpty()) { AppendPreview(Preview, TEXT("\n") + Card.Environment.ToString() + TEXT("\n")); }
    if (!Card.References.IsEmpty()) { AppendPreview(Preview, TEXT("\n") + Card.References.ToString() + TEXT("\n")); }
    return FinishPreview(MoveTemp(Preview));
}
