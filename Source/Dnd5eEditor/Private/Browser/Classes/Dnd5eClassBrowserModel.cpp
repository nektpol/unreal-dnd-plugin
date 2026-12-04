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
 const FDnd5eRecordId Previous=bHasClass?SelectedClass.Header.RecordId:FDnd5eRecordId{},Sub=bHasSubclass?SelectedSubclass.Header.RecordId:FDnd5eRecordId{};
 Catalog=Value;AllRows.Reset();ClearSelection();
 if (Value)
 {
  for (const auto& Id:Value->QueryIds(TEXT(""),Dnd5e::Category::Class))
  { FDnd5eClassRecord R;if (Value->TryGetRecord(Id,R)) { AllRows.Add(Row(R)); } }
 }
 Sort(AllRows);FilterRows();
 if (VisibleRows.ContainsByPredicate([&](const auto& X){return X->Id==Previous;})) { SelectClass(Previous);SelectSubclass(Sub); }
}
void FDnd5eClassBrowserModel::FilterRows()
{ VisibleRows.Reset();for (const auto& R:AllRows) { if (Filter.IsEmpty()||R->Name.Contains(Filter,ESearchCase::IgnoreCase)) { VisibleRows.Add(R); } } }
void FDnd5eClassBrowserModel::SetFilter(const FString& Text)
{
 Filter=Text.TrimStartAndEnd();FilterRows();
 if (bHasClass&&!VisibleRows.ContainsByPredicate([&](const auto& X){return X->Id==SelectedClass.Header.RecordId;})) { ClearSelection(); }
}
void FDnd5eClassBrowserModel::ClearSelection()
{ SelectedClass={};SelectedSubclass={};bHasClass=false;bHasSubclass=false;Subclasses.Reset();Features.Reset(); }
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
bool FDnd5eClassBrowserModel::SelectSubclass(const FDnd5eRecordId& Id)
{
 if (!bHasClass) { return false; }
 if (!Id.Category.IsValid()) { SelectedSubclass={};bHasSubclass=false;RebuildFeatures();return true; }
 if (!Subclasses.ContainsByPredicate([&](const auto& R){return R->Id==Id;})) { return false; }
 FDnd5eClassRecord R;if (!Catalog.IsValid()||!Catalog->TryGetRecord(Id,R)) { return false; }
 SelectedSubclass=MoveTemp(R);bHasSubclass=true;RebuildFeatures();return true;
}
void FDnd5eClassBrowserModel::RebuildFeatures()
{
 Features.Reset();if (!bHasClass||!Catalog.IsValid()) { return; }
 const auto Add=[&](const FDnd5eClassRecord& R,bool bSubclass)
 {
  for (const auto& Link:R.Features)
  {
   if (Features.Num()>=1024) { break; }
   FDnd5eClassBrowserFeature F;F.Link=Link;F.bSubclass=bSubclass;F.bResolved=Catalog->TryGetRecord(Link.TargetId,F.Record);
   if (F.bResolved) { F.Level=F.Record.Level; }
   else if (const auto* Q=Link.EffectiveSelector.Qualifier.GetPtr<FDnd5eClassFeatureSelector>()) { F.Level=Q->Level; }
   else if (const auto* Sub=Link.EffectiveSelector.Qualifier.GetPtr<FDnd5eSubclassFeatureSelector>()) { F.Level=Sub->ClassFeature.Level; }
   Features.Add(MoveTemp(F));
  }
 };
 Add(SelectedClass,false);if (bHasSubclass) { Add(SelectedSubclass,true); }
 Features.StableSort([](const auto& A,const auto& B){return A.Level!=B.Level?A.Level<B.Level:A.bSubclass<B.bSubclass;});
}
