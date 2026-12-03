#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5eJsonReader
{
 bool ReadSourceMemberships(const FJsonObject& Object, const FString& Pointer, TArray<FDnd5eSourceMembership>& Memberships, FReadState& State)
 {
		struct FMembershipField { const TCHAR* Key; const TCHAR* Id; bool AllowsName; };
		const FMembershipField Fields[] = {
			{TEXT("srd"), TEXT("5etools.srd"), true}, {TEXT("srd52"), TEXT("5etools.srd52"), true},
			{TEXT("basicRules"), TEXT("5etools.basicRules"), false}, {TEXT("basicRules2024"), TEXT("5etools.basicRules2024"), false}
		};
		Memberships.Reset();
		for (const auto& Field : Fields)
		{
			const auto Value = FindExactField(Object, Field.Key); if (!Value) { continue; }
			FDnd5eSourceMembership Membership; Membership.MembershipId = Field.Id;
			if (Value->Type == EJson::Boolean) { Membership.Inclusion = Value->AsBool() ? EDnd5eSourceInclusion::Included : EDnd5eSourceInclusion::Excluded; }
			else if (Field.AllowsName && Value->Type == EJson::String && IsValidIdentityText(Value->AsString()))
			{
				Membership.Inclusion = EDnd5eSourceInclusion::IncludedWithAlternateName; Membership.AlternateName = Value->AsString();
			}
			else { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, Field.Key), TEXT("Source membership needs a Boolean or a supported nonblank alternate name.")); }
			Memberships.Add(MoveTemp(Membership));
		}
  return true;
 }

 bool ReadActivationTimeValue(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, FDnd5eCastingTime& Time, FReadState& State)
 {
  Time = {}; TSharedPtr<FJsonObject> Entry;
  if (!RequireObject(Value, Pointer, Entry, State) || !CheckAllowedKeys(*Entry,
   {TEXT("number"), TEXT("unit"), TEXT("condition"), TEXT("note")}, Pointer, State)) { return false; }
  FString Unit, Literal;
  if (!ReadRequiredString(*Entry, TEXT("unit"), Pointer, Unit, State)) { return false; }
  const struct { const TCHAR* Name; FGameplayTag Tag; } Units[] = {
   {TEXT("action"), Dnd5e::Activation::Time::Action}, {TEXT("bonus"), Dnd5e::Activation::Time::BonusAction},
   {TEXT("reaction"), Dnd5e::Activation::Time::Reaction}, {TEXT("round"), Dnd5e::Activation::Time::Round},
   {TEXT("minute"), Dnd5e::Activation::Time::Minute}, {TEXT("hour"), Dnd5e::Activation::Time::Hour}, {TEXT("special"), Dnd5e::Activation::Time::Special}
  };
  for (const auto& Known : Units) { if (Unit.Equals(Known.Name, ESearchCase::CaseSensitive)) { Time.Unit = Known.Tag; break; } }
  if (!Time.Unit.IsValid()) { return Fail(State, Codes::UnsupportedRequiredValue, AppendPointer(Pointer, TEXT("unit")), TEXT("Unsupported activation unit.")); }
  if ((!Unit.Equals(TEXT("special"), ESearchCase::CaseSensitive) || FindExactField(*Entry, TEXT("number")).IsValid()) &&
   !ReadRequiredInteger(*Entry, TEXT("number"), Pointer, 1, MAX_int32, Time.Quantity, Literal, State)) { return false; }
  for (const TCHAR* Field : {TEXT("condition"), TEXT("note")})
  {
   if (const auto Text = FindExactField(*Entry, Field))
   {
    FString Content;
    if (!ReadRequiredString(*Entry, Field, Pointer, Content, State)) { return false; }
    FDnd5eContentBlock Block;
    if (!ReadContent(Text, AppendPointer(Pointer, Field), Block, State)) { return false; }
    (FCString::Strcmp(Field, TEXT("condition")) == 0 ? Time.Condition : Time.Note).Add(MoveTemp(Block));
   }
  }
  return true;
 }
}
