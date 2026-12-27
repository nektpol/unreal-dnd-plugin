// Developed by Neko Creative Technologies
#include "Browser/Classes/Dnd5eClassBrowserModel.h"
#include "Dnd5eTags.h"

namespace
{
 FDnd5eClassBrowserRowPtr Row(const FDnd5eClassRecord& R)
 {
  auto X=MakeShared<FDnd5eClassBrowserRow>();X->Id=R.Header.RecordId;X->Name=R.Header.DisplayName;X->Source=R.Identity.SourceId;
  X->Label=X->Name+TEXT(" | ")+X->Source;return X;
 }
 void Sort(TArray<FDnd5eClassBrowserRowPtr>& Rows)
 {
  Rows.Sort([](const auto& A,const auto& B)
  { const int32 Name=A->Name.Compare(B->Name,ESearchCase::IgnoreCase);if (Name!=0) { return Name<0; } const int32 Source=A->Source.Compare(B->Source);if (Source!=0) { return Source<0; } return (A->Id.DatasetNamespace+A->Id.SourceKey)<(B->Id.DatasetNamespace+B->Id.SourceKey); });
 }
}
void FDnd5eClassBrowserModel::Refresh(UDnd5eClassCatalogObject* Value)
{
 const FDnd5eRecordId Previous = SelectedClass.Header.RecordId;
 TArray<FDnd5eRecordId> PreviousSubclasses;
 for (const auto& Subclass : SelectedSubclasses) { PreviousSubclasses.Add(Subclass.Header.RecordId); }
 Catalog=Value;AllRows.Reset();ClearSelection();
 if (Value)
 {
  for (const auto& Id:Value->QueryIds(TEXT(""),Dnd5e::Category::Class))
  { FDnd5eClassRecord R;if (Value->TryGetRecord(Id,R)) { AllRows.Add(Row(R)); } }
 }
 Sort(AllRows);FilterRows();
 if (VisibleRows.ContainsByPredicate([&](const auto& X){return X->Id==Previous;}) && SelectClass(Previous))
 {
  for (const auto& Id : PreviousSubclasses) { SetSubclassSelected(Id, true); }
 }
}
void FDnd5eClassBrowserModel::FilterRows()
{ VisibleRows.Reset();for (const auto& R:AllRows) { if (Filter.IsEmpty()||R->Name.Contains(Filter,ESearchCase::IgnoreCase)) { VisibleRows.Add(R); } } }
void FDnd5eClassBrowserModel::SetFilter(const FString& Text)
{
 Filter=Text.TrimStartAndEnd();FilterRows();
 if (bHasClass&&!VisibleRows.ContainsByPredicate([&](const auto& X){return X->Id==SelectedClass.Header.RecordId;})) { ClearSelection(); }
}
void FDnd5eClassBrowserModel::ClearSelection()
{ SelectedClass={};SelectedSubclasses.Reset();bHasClass=false;Subclasses.Reset();Features.Reset(); }
bool FDnd5eClassBrowserModel::SelectClass(const FDnd5eRecordId& Id)
{
 FDnd5eClassRecord Candidate;auto* C=Catalog.Get();
 if (!C||!C->TryGetRecord(Id,Candidate)||Id.Category!=Dnd5e::Category::Class) { return false; }
 ClearSelection();SelectedClass=MoveTemp(Candidate);bHasClass=true;
 for (const auto& ChildId:C->QueryIds(Id.DatasetNamespace,Dnd5e::Category::Subclass))
 {
  FDnd5eClassRecord Child;FDnd5eRecordId Parent;
  if (C->TryGetRecord(ChildId,Child)&&Dnd5e::Classes::TryMakeId(Id.DatasetNamespace,Child.ParentClass,Parent)&&Parent==Id) { Subclasses.Add(Row(Child)); }
 }
 Sort(Subclasses);RebuildFeatures();return true;
}
bool FDnd5eClassBrowserModel::IsSubclassSelected(const FDnd5eRecordId& Id) const
{
 return SelectedSubclasses.ContainsByPredicate([&Id](const auto& Record) { return Record.Header.RecordId == Id; });
}

bool FDnd5eClassBrowserModel::SetSubclassSelected(const FDnd5eRecordId& Id, bool bSelected)
{
 const int32 Position = Subclasses.IndexOfByPredicate([&Id](const auto& Row) { return Row->Id == Id; });
 if (Position == INDEX_NONE || IsSubclassSelected(Id) == bSelected) { return false; }
 if (bSelected)
 {
  FDnd5eClassRecord Record;
  if (!Catalog.IsValid() || !Catalog->TryGetRecord(Id, Record)) { return false; }
  int32 InsertAt = 0;
  for (int32 Index = 0; Index < Position; ++Index)
  {
   InsertAt += IsSubclassSelected(Subclasses[Index]->Id) ? 1 : 0;
  }
  SelectedSubclasses.Insert(MoveTemp(Record), InsertAt);
 }
 else
 {
  SelectedSubclasses.RemoveAll([&Id](const auto& Record) { return Record.Header.RecordId == Id; });
 }
 RebuildFeatures();
 return true;
}

void FDnd5eClassBrowserModel::RebuildFeatures()
{
 Features.Reset();
 if (!bHasClass || !Catalog.IsValid()) { return; }

 TMap<int32, int32> SubclassInsertionOrder;
 const auto Add = [&](const FDnd5eClassRecord& Owner, bool bSubclass)
 {
  for (const auto& Link : Owner.Features)
  {
   if (Features.Num() >= 1024) { break; }
   auto& Feature = Features.AddDefaulted_GetRef();
   Feature.Link = Link;
   Feature.bSubclass = bSubclass;
   Feature.bResolved = Catalog->TryGetRecord(Link.TargetId, Feature.Record);
   if (Feature.bResolved) { Feature.Level = Feature.Record.Level; }
   else if (const auto* Class = Link.EffectiveSelector.Qualifier.GetPtr<FDnd5eClassFeatureSelector>()) { Feature.Level = Class->Level; }
   else if (const auto* Subclass = Link.EffectiveSelector.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>())
   {
    Feature.Level = Subclass->ClassFeature.Level;
   }

   if (bSubclass)
   {
    Feature.SubclassName = Owner.Header.DisplayName;
    const auto* Anchor = SubclassInsertionOrder.Find(Feature.Level);
    Feature.OrderAtLevel = Anchor ? *Anchor : MAX_int32;
   }
   else
   {
    Feature.OrderAtLevel = Features.Num() * 2;
    if (Link.bGainSubclassFeature && !SubclassInsertionOrder.Contains(Feature.Level))
    {
     SubclassInsertionOrder.Add(Feature.Level, Feature.OrderAtLevel + 1);
    }
   }
  }
 };
 Add(SelectedClass, false);
 for (const auto& Subclass : SelectedSubclasses) { Add(Subclass, true); }
 Features.StableSort([](const auto& A, const auto& B)
 {
  return A.Level != B.Level ? A.Level < B.Level : A.OrderAtLevel < B.OrderAtLevel;
 });
}
