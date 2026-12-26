// Developed by Neko Creative Technologies
#pragma once
#include "Recipes/Dnd5eRecipeRecord.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Recipes
{
 using namespace PublicationFields;

 inline double Quantity(const FDnd5eNumber& N)
 { return N.Kind==EDnd5eNumberKind::Integer?N.Integer:N.Decimal; }

 inline FString FormatAmount(const FDnd5eNumber& N,const FString& Mode)
 {
  const double Value=Quantity(N);
  if (Mode.IsEmpty()) { return N.SourceLiteral; }
  if (Mode==TEXT("c")) { return FString::FromInt(FMath::CeilToInt(Value)); }
  if (Mode==TEXT("v"))
  {
   const int32 Whole=FMath::FloorToInt(Value);
   const double Part=Value-Whole;
   if (Part==0) { return FString::FromInt(Whole); }
   static const TPair<double,const TCHAR*> Fractions[]={
    {0.125,TEXT("\u215b")},{0.25,TEXT("\u00bc")},{0.33,TEXT("\u2153")},{0.5,TEXT("\u00bd")},
    {0.67,TEXT("\u2154")},{0.75,TEXT("\u00be")},{0.3,TEXT("3/10")}};
   for (const auto& Pair:Fractions)
   {
    if (FMath::IsNearlyEqual(Part,Pair.Key,1.e-8))
    { return (Whole?FString::FromInt(Whole)+(Pair.Key==0.3?TEXT(" "):TEXT("")):FString())+Pair.Value; }
   }
   return N.SourceLiteral;
  }
  if (Mode!=TEXT("x")&&Mode!=TEXT("xt")&&Mode!=TEXT("cxt")) { return {}; }
  static const TCHAR* Words[]={TEXT("zero"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),
   TEXT("six"),TEXT("seven"),TEXT("eight"),TEXT("nine"),TEXT("ten"),TEXT("eleven"),TEXT("twelve")};
  const double Count=Mode==TEXT("cxt")?FMath::CeilToDouble(Value):Value;
  FString Result=Count==0.5?TEXT("one-half"):Count<UE_ARRAY_COUNT(Words)&&Count==FMath::FloorToDouble(Count)?
   FString(Words[static_cast<int32>(Count)]):FString::SanitizeFloat(Count,0);
  if (Mode.EndsWith(TEXT("t"))) { Result[0]=FChar::ToUpper(Result[0]); }
  return Result;
 }

 // Resolve slots before parsing inline tags, preserving the original template and every amount.
 inline bool Expand(const FDnd5eRecipeLine& Line,FString& Out,TSet<int32>& Used)
 {
  const FString& Input=Line.SourceText;
  int32 Cursor=0;
  while (Cursor<Input.Len())
  {
   const auto Find=[&](const TCHAR* Pattern,int32 Start)
   { return Input.Find(Pattern,ESearchCase::CaseSensitive,ESearchDir::FromStart,Start); };
   const int32 Start=Find(TEXT("{="),Cursor);
   if (Start==INDEX_NONE) { Out+=Input.Mid(Cursor);break; }
   const bool Unit=Start-Cursor>=7&&Input.Mid(Start-7,7)==TEXT("{@unit ");
   Out+=Input.Mid(Cursor,Start-Cursor-(Unit?7:0));
   const int32 End=Find(TEXT("}"),Start+2);
   if (End==INDEX_NONE) { return false; }
   FString Slot=Input.Mid(Start+2,End-Start-2),Mode;
   if (int32 Slash;Slot.FindChar(TEXT('/'),Slash))
   { Mode=Slot.Mid(Slash+1);Slot.LeftInline(Slash);if (Mode.IsEmpty()) { return false; } }
   if (Slot.Len()!=7||!Slot.StartsWith(TEXT("amount"),ESearchCase::CaseSensitive)) { return false; }
   const int32 Index=Slot[6]-TEXT('1');
   if (!Line.Amounts.IsValidIndex(Index)) { return false; }
   Used.Add(Index);
   const auto& N=Line.Amounts[Index];
   const FString Rendered=FormatAmount(N,Mode);
   if (Rendered.IsEmpty()) { return false; }
   Cursor=End+1;
   if (!Unit) { Out+=Rendered;continue; }
   const int32 Close=Find(TEXT("}"),Cursor);
   if (Close==INDEX_NONE||Input[Cursor]!=TEXT('|')) { return false; }
   TArray<FString> Forms;
   Input.Mid(Cursor+1,Close-Cursor-1).ParseIntoArray(Forms,TEXT("|"),false);
   if (Forms.Num()!=2||Forms[0].IsEmpty()||Forms[1].IsEmpty()) { return false; }
   Out+=Forms[Quantity(N)>1?1:0];Cursor=Close+1;
  }
  return !Out.Contains(TEXT("{@unit "));
 }

 inline bool ReadLine(const Value& V,const FString& At,FDnd5eRecipeLine& L,FReadState& S)
 {
  L.Metadata=MakeContentMetadata(At,S);
  FString P=At;
  if (V&&V->Type==EJson::String)
  { if (!GrantValues::Text(V,P,L.SourceText,S)) { return false; } }
  else
  {
   TSharedPtr<FJsonObject> O;FString Type;
   if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("type"),TEXT("entry"),TEXT("amount1"),TEXT("amount2"),
       TEXT("amount3"),TEXT("amount4"),TEXT("amount5")},At,S)||!Text(*O,TEXT("type"),At,Type,S)||!Text(*O,TEXT("entry"),At,L.SourceText,S)) { return false; }
   if (Type!=TEXT("ingredient")) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected an ingredient.")); }
   P=AppendPointer(At,TEXT("entry"));
   for (int32 I=1;I<=5;++I)
   {
    const FString Field=FString::Printf(TEXT("amount%d"),I);
    const auto Item=FindExactField(*O,*Field);
    if (!Item) { continue; }
    const FString Path=AppendPointer(At,Field);
    auto& N=L.Amounts.AddDefaulted_GetRef();
    if (Item->Type!=EJson::Number||I!=L.Amounts.Num())
    { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected consecutive numeric amounts starting with amount1.")); }
    if (!ReadNumberValue(Item,Path,N,S)) { return false; }
    if ((N.Kind!=EDnd5eNumberKind::Integer&&N.Kind!=EDnd5eNumberKind::Decimal)||!FMath::IsFinite(Quantity(N))||Quantity(N)<=0||Quantity(N)>MAX_int32)
    { return Fail(S,Codes::InvalidFieldValue,Path,TEXT("Expected a positive recipe amount.")); }
   }
  }
  FString Expanded;TSet<int32> Used;
  if (!Expand(L,Expanded,Used)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Invalid recipe placeholder, modifier or unit.")); }
  for (int32 I=0;I<L.Amounts.Num();++I)
  {
   if (!Used.Contains(I))
   { AddDiagnostic(S,EDnd5eDiagnosticSeverity::Warning,TEXT("Dnd5e.Recipes.UnusedAmount"),At+FString::Printf(TEXT("/amount%d"),I+1),TEXT("Amount retained but unused in the source template.")); }
  }
  return ReadInlines(Expanded,P,L.Display,S);
 }
}
