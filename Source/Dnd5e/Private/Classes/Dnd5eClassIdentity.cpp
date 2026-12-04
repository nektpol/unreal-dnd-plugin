#include "Classes/Dnd5eClassTypes.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Dnd5eTags.h"

namespace
{
 bool Part(const FString& Input, FString& Out) { return Dnd5e::IdentityInternal::NormalizeIdPart(Input, true, Out); }
 bool Level(const FString& Input, int32& Out)
 {
  const FString S = Input.TrimStartAndEnd(); if (S.IsEmpty() || S.Len() > 2) { return false; }
  for (TCHAR C : S) { if (C < '0' || C > '9') { return false; } }
  Out = FCString::Atoi(*S); return Out >= 1 && Out <= 20;
 }
}

bool Dnd5e::Classes::IsCategory(FGameplayTag Category)
{ return Category == Dnd5e::Category::Class || Category == Dnd5e::Category::Subclass || Category == Dnd5e::Category::ClassFeature || Category == Dnd5e::Category::SubclassFeature; }

bool Dnd5e::Classes::TryMakeId(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, FDnd5eRecordId& Out)
{
 using namespace Dnd5e::IdentityInternal;
 Out = {}; FString Scope, Name, Source;
 const UScriptStruct* Expected = Selector.Category==Dnd5e::Category::Subclass?FDnd5eSubclassSelector::StaticStruct():Selector.Category==Dnd5e::Category::ClassFeature?FDnd5eClassFeatureSelector::StaticStruct():Selector.Category==Dnd5e::Category::SubclassFeature?FDnd5eSubclassFeatureSelector::StaticStruct():nullptr;
 if (Selector.Qualifier.GetScriptStruct()!=Expected) { return false; }
 if (!IsCategory(Selector.Category) || !NormalizeIdPart(DatasetNamespace, false, Scope) || !Selector.bHasSource || !Part(Selector.Name, Name) || !Part(Selector.SourceId, Source)) { return false; }
 TArray<FString> Parts; Parts.Add(Name);
 const FDnd5eClassFeatureSelector* Feature = nullptr;
 if (Selector.Category == Dnd5e::Category::Subclass)
 {
  const auto* Q = Selector.Qualifier.GetPtr<FDnd5eSubclassSelector>(); FString Class, ClassSource;
  if (!Q || !Q->bHasClassSource || !Part(Q->ClassName, Class) || !Part(Q->ClassSourceId, ClassSource)) { return false; }
  Parts.Add(Class); Parts.Add(ClassSource);
 }
 else if (Selector.Category == Dnd5e::Category::ClassFeature) { Feature = Selector.Qualifier.GetPtr<FDnd5eClassFeatureSelector>(); if (!Feature) { return false; } }
 else if (Selector.Category == Dnd5e::Category::SubclassFeature)
 {
  const auto* Q = Selector.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>(); if (!Q) { return false; } Feature = &Q->ClassFeature;
 }
 else if (Selector.Qualifier.IsValid()) { return false; }
 if (Feature)
 {
  FString Class, ClassSource;
  if (!Feature->bHasClassSource || !Part(Feature->ClassName, Class) || !Part(Feature->ClassSourceId, ClassSource) || Feature->Level < 1 || Feature->Level > 20) { return false; }
  Parts.Add(Class); Parts.Add(ClassSource);
  if (Selector.Category == Dnd5e::Category::SubclassFeature)
  {
   const auto& Q = Selector.Qualifier.Get<FDnd5eSubclassFeatureSelector>(); FString Subclass, SubclassSource;
   if (!Q.bHasSubclassSource || !Part(Q.SubclassShortName, Subclass) || !Part(Q.SubclassSourceId, SubclassSource)) { return false; }
   Parts.Add(Subclass); Parts.Add(SubclassSource);
  }
  Parts.Add(FString::FromInt(Feature->Level));
 }
 Parts.Add(Source);
 for (auto& P : Parts) { P = EscapeIdPart(P); }
 Out.DatasetNamespace = Scope; Out.Category = Selector.Category;
 Out.SourceKey = TEXT("dnd5e:class:v1:") + FString::Join(Parts, TEXT("|")); return true;
}

bool Dnd5e::Classes::CompleteSelector(const FDnd5eRecordSelector& Declared, FDnd5eRecordSelector& Out)
{
 Out = Declared;
 if (auto* Q = Out.Qualifier.GetMutablePtr<FDnd5eClassFeatureSelector>())
 {
  if (!Q->bHasClassSource) { Q->bHasClassSource = true; Q->ClassSourceId = TEXT("PHB"); }
  if (!Out.bHasSource) { Out.bHasSource = true; Out.SourceId = Q->ClassSourceId; }
 }
 else if (auto* Sub = Out.Qualifier.GetMutablePtr<FDnd5eSubclassFeatureSelector>())
 {
  if (!Sub->ClassFeature.bHasClassSource) { Sub->ClassFeature.bHasClassSource = true; Sub->ClassFeature.ClassSourceId = TEXT("PHB"); }
  if (!Sub->bHasSubclassSource) { Sub->bHasSubclassSource = true; Sub->SubclassSourceId = TEXT("PHB"); }
  if (!Out.bHasSource) { Out.bHasSource = true; Out.SourceId = Sub->SubclassSourceId; }
 }
 FDnd5eRecordId Id; return TryMakeId(TEXT("validation"), Out, Id);
}

bool Dnd5e::Classes::ParseFeatureUid(const FString& Uid, FGameplayTag Category, bool bApplySourceDefaults, FDnd5eRecordSelector& Out)
{
 Out = {}; TArray<FString> P; Uid.ParseIntoArray(P, TEXT("|"), false);
 const bool Subclass = Category == Dnd5e::Category::SubclassFeature;
 if ((!Subclass && Category != Dnd5e::Category::ClassFeature) || P.Num() < (Subclass ? 6 : 4) || P.Num() > (Subclass ? 8 : 6)) { return false; }
 for (auto& S : P) { S.TrimStartAndEndInline(); for (TCHAR C : S) { if (FChar::IsControl(C) || C == '{' || C == '}') { return false; } } }
 FDnd5eRecordSelector S; S.Category = Category; S.Name = P[0]; FString Check;
 if (!Part(S.Name, Check) || !Part(P[1], Check)) { return false; }
 FDnd5eClassFeatureSelector Feature; Feature.ClassName = P[1]; Feature.bHasClassSource = !P[2].IsEmpty(); Feature.ClassSourceId = P[2];
 if (!Level(P[Subclass ? 5 : 3], Feature.Level)) { return false; }
 if (Subclass)
 {
  FDnd5eSubclassFeatureSelector Q; Q.ClassFeature = Feature; Q.SubclassShortName = P[3]; Q.bHasSubclassSource = !P[4].IsEmpty(); Q.SubclassSourceId = P[4];
  if (!Part(Q.SubclassShortName, Check)) { return false; } S.Qualifier = FInstancedStruct::Make<FDnd5eSubclassFeatureSelector>(Q);
 }
 else { S.Qualifier = FInstancedStruct::Make<FDnd5eClassFeatureSelector>(Feature); }
 const int32 At = Subclass ? 6 : 4; if (P.Num() > At && !P[At].IsEmpty()) { S.bHasSource = true; S.SourceId = P[At]; }
 if (bApplySourceDefaults) { return CompleteSelector(S, Out); } Out = MoveTemp(S); return true;
}
