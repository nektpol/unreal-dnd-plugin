// Developed by Neko Creative Technologies
#include "Browser/Life/SDnd5eLifeBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/Life/Dnd5eEditorLifeDatasetSubsystem.h"
#include "Life/Dnd5eLifeLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Dnd5eTags.h"
#include "Widgets/SBoxPanel.h"

#include "Widgets/Input/SButton.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Encounter/Dnd5eEncounterLibrary.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
using namespace Dnd5eBrowserContent;

namespace
{
 FString KindName(FGameplayTag Kind)
 {
  if (Kind==Dnd5e::Life::NameTable) { return TEXT("Names"); }
  if (Kind==Dnd5e::Life::ClassHistory) { return TEXT("Class history"); }
  if (Kind==Dnd5e::Life::BackgroundHistory) { return TEXT("Background history"); }
  return TEXT("Trinkets");
 }

 template<typename Catalog>
 TArray<FDnd5eRecordId> MatchesFor(const Catalog* C,const FDnd5eRecordSelector& Target)
 {
  if (!C) { return {}; }
  TSet<FString> Scopes;
  for (const auto& Id:C->QueryIds(TEXT(""),Target.Category)) { Scopes.Add(Id.DatasetNamespace); }
  TArray<FDnd5eRecordId> Matches;
  for (const auto& Scope:Scopes)
  {
   TArray<FDnd5eRecordId> Candidates;
   C->MatchSelector(Scope,Target,Candidates);
   Matches.Append(Candidates);
  }
  return Matches;
 }

 TArray<FDnd5eRecordId> ResolveLifeLink(const FDnd5eRecordSelector& Target)
 {
  if (!GEditor) { return {}; }
  if (Target.Category==Dnd5e::Category::Class)
  {
   const auto* Session=GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>();
   return Session?MatchesFor(Session->GetCatalog(),Target):TArray<FDnd5eRecordId>();
  }
  if (Target.Category==Dnd5e::Category::Background)
  {
   const auto* Session=GEditor->GetEditorSubsystem<UDnd5eEditorOriginDatasetSubsystem>();
   return Session?MatchesFor(Session->GetCatalog(),Target):TArray<FDnd5eRecordId>();
  }
  const auto* Bestiary=GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>();
  return UDnd5eEncounterLibrary::FindEncounterCreatures(Bestiary?Bestiary->GetCatalog():nullptr,Target);
 }
}

void SDnd5eLifeBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eLifeBrowserSelection>());
 ConstructBrowser(TEXT("Load names and life history"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadLifeDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenLifeDatasetSettings();return FReply::Handled();}),TEXT("Entries"),false);
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorLifeDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eLifeBrowser::RefreshCatalog); }
 if (GEditor)
 {
  Classes=GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>();
  Origins=GEditor->GetEditorSubsystem<UDnd5eEditorOriginDatasetSubsystem>();
  if (Classes.IsValid()) { ClassChanged=Classes->OnCatalogChanged().AddSP(this,&SDnd5eLifeBrowser::RefreshCatalog); }
  if (Origins.IsValid()) { OriginChanged=Origins->OnCatalogChanged().AddSP(this,&SDnd5eLifeBrowser::RefreshCatalog); }
  BestiarySession=GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>();
  if (BestiarySession.IsValid())
  { BestiaryChanged=BestiarySession->OnCatalogChanged().AddSP(this,&SDnd5eLifeBrowser::RefreshCatalog); }
 }
 RefreshCatalog();
}
SDnd5eLifeBrowser::~SDnd5eLifeBrowser()
{
 if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); }
 if (Classes.IsValid()) { Classes->OnCatalogChanged().Remove(ClassChanged); }
 if (Origins.IsValid()) { Origins->OnCatalogChanged().Remove(OriginChanged); }
 if (BestiarySession.IsValid()) { BestiarySession->OnCatalogChanged().Remove(BestiaryChanged); }
}
UDnd5eLifeCatalogObject* SDnd5eLifeBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eLifeBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect names and life history.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d name and life records"),Rows.Num(),AllRows.Num()));
}
void SDnd5eLifeBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT("")))
  {
   FDnd5eLifeRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=KindName(Id.Category);
   AllRows.Add(Row);
  }
 }
}
void SDnd5eLifeBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eLifeLibrary::CollectLifeReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 auto& Links=*Pages[2];
 Heading(Links,FString::Printf(TEXT("References (%d)"),Refs.Num()));
 for (const auto& Ref:Refs)
 {
  if (!Ref.Reference.bHasTargetSelector) { continue; }
  const auto& Target=Ref.Reference.TargetSelector;
  const FString Label=Target.Name+TEXT("  |  ")+(Target.bHasSource?Target.SourceId:Target.Category==Dnd5e::Category::Creature?TEXT("MM (default)"):TEXT("Source omitted"))+TEXT("  |  ")+Ref.ContentPath;
  const FString Destination=Target.Category==Dnd5e::Category::Class?TEXT("Classes"):
   Target.Category==Dnd5e::Category::Background?TEXT("Origins"):TEXT("Bestiary");
  if (Target.Category!=Dnd5e::Category::Creature&&Target.Category!=Dnd5e::Category::Class&&Target.Category!=Dnd5e::Category::Background)
  { Text(Links,FText::FromString(Target.Category.ToString()+TEXT("  ")+Label));continue; }
  const auto Matches=ResolveLifeLink(Target);
  if (Matches.Num()!=1)
  {
   const FString Status=Matches.IsEmpty()?TEXT("Unavailable  |  "):TEXT("Multiple matches  |  ");
   Text(Links,FText::FromString(Status+Label));
   continue;
  }
  Links.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,2)
  [
   SNew(SButton).Text(FText::FromString(TEXT("Open in ")+Destination+TEXT("  |  ")+Label))
   .OnClicked_Lambda([Target]()
   {
    const auto Candidates=ResolveLifeLink(Target);
    if (Candidates.Num()==1)
    { FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenLifeReference(Candidates[0]); }
    return FReply::Handled();
   })
  ];
 }
}

void SDnd5eLifeBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 Fact(Box,TEXT("Category"),KindName(R.Header.RecordId.Category));
 for (const auto& Group:R.Sections)
 {
  FString Title=Group.Label;
  if (!Group.DiceExpression.IsEmpty()) { Title+=TEXT("  |  ")+Group.DiceExpression; }
  Heading(Box,Title);
  for (const auto& Entry:Group.Entries)
  {
   const FString End=Entry.bPercentileZero?TEXT("00"):FString::FromInt(Entry.Maximum);
   const FString Range=Entry.Minimum==Entry.Maximum?End:FString::FromInt(Entry.Minimum)+TEXT("\u2013")+End;
   Fact(Box,*Range,Dnd5eBrowserText::FormatRichInlines(Entry.Result).ToString(),true);
  }
 }
}
