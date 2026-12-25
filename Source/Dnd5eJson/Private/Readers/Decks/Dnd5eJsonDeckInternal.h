// Developed by Neko Creative Technologies
#pragma once
#include "Decks/Dnd5eDeckRecord.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

namespace Dnd5eJsonReader::Decks
{
 using namespace PublicationFields;
 using Record=FDnd5eDeckRecord;
 using Kind=EDnd5eDeckKind;
 struct FCopy
 {
  FDnd5eRecordId Parent;
  TSet<FString> Preserve;
  int32 Index=INDEX_NONE;
  FDnd5eContentBlock Replacement;
  bool bHasPage=false;
 };

 inline bool CardUid(const FString& Uid,const FString& P,FDnd5eRecordSelector& Target,FReadState& S)
 {
  TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);FString Display;
  if (Parts.Num()<2||Parts.Num()>3||!TryReadRecordSelector(TEXT("card"),Parts,Target,Display))
  { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Expected card name, set and optional publication.")); }
  // 5etools card UIDs default to DMG. Ordinary inline selectors keep the source omission.
  if (!Target.bHasSource) { Target.bHasSource=true;Target.SourceId=TEXT("DMG"); }
  return true;
 }

 bool ReadSpreads(const Value& V,const FString& At,TArray<FDnd5eDeckSpread>& Out,FReadState& S);
 bool ReadCopy(const Value& V,const FString& At,FCopy& Copy,FReadState& S);
 bool ApplyCopies(TArray<Record>& Records,const TMap<FDnd5eRecordId,int32>& Ids,const TMap<int32,FCopy>& Copies,TArray<FDnd5eDiagnostic>& Issues);
}
