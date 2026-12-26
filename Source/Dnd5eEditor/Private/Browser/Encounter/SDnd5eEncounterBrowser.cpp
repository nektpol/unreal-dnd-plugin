// Developed by Neko Creative Technologies
#include "Browser/Encounter/SDnd5eEncounterBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/Encounter/Dnd5eEditorEncounterDatasetSubsystem.h"
#include "Encounter/Dnd5eEncounterLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Dnd5eTags.h"
#include "Widgets/SBoxPanel.h"

#include "Widgets/Input/SButton.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
using namespace Dnd5eBrowserContent;

namespace
{
 TArray<FDnd5eRecordId> ResolveEncounterCreature(const FDnd5eRecordSelector& Target)
 {
  const auto* Bestiary=GEditor?GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>():nullptr;
  const auto* Creatures=Bestiary?Bestiary->GetCatalog():nullptr;
  return UDnd5eEncounterLibrary::FindEncounterCreatures(Creatures,Target);
 }

}

void SDnd5eEncounterBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eEncounterBrowserSelection>());
 ConstructBrowser(TEXT("Load encounters"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadEncounterDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenEncounterDatasetSettings();return FReply::Handled();}),TEXT("Tables"),false);
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorEncounterDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eEncounterBrowser::RefreshCatalog); }
 if (GEditor)
 {
  BestiarySession=GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>();
  if (BestiarySession.IsValid())
  { BestiaryChanged=BestiarySession->OnCatalogChanged().AddSP(this,&SDnd5eEncounterBrowser::RefreshCatalog); }
 }
 RefreshCatalog();
}
SDnd5eEncounterBrowser::~SDnd5eEncounterBrowser()
{
 if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); }
 if (BestiarySession.IsValid()) { BestiarySession->OnCatalogChanged().Remove(BestiaryChanged); }
}
UDnd5eEncounterCatalogObject* SDnd5eEncounterBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eEncounterBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect encounters.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d encounter collections"),Rows.Num(),AllRows.Num()));
}
void SDnd5eEncounterBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT("")))
  {
   FDnd5eEncounterRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=FString::Printf(TEXT("%d tables"),R.Tables.Num());
   AllRows.Add(Row);
  }
 }
}
void SDnd5eEncounterBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eEncounterLibrary::CollectEncounterReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 auto& Links=*Pages[2];
 Heading(Links,FString::Printf(TEXT("References (%d)"),Refs.Num()));
 for (const auto& Ref:Refs)
 {
  if (!Ref.Reference.bHasTargetSelector) { continue; }
  const auto& Target=Ref.Reference.TargetSelector;
  const FString Label=Target.Name+TEXT("  |  ")+(Target.bHasSource?Target.SourceId:Target.Category==Dnd5e::Category::Creature?TEXT("MM (default)"):TEXT("Source omitted"))+TEXT("  |  ")+Ref.ContentPath;
  if (Target.Category!=Dnd5e::Category::Creature) { Text(Links,FText::FromString(Target.Category.ToString()+TEXT("  ")+Label));continue; }
  const auto Matches=ResolveEncounterCreature(Target);
  if (Matches.Num()!=1)
  {
   const FString Status=Matches.IsEmpty()?TEXT("Unavailable in Bestiary  |  "):TEXT("Multiple matches  |  ");
   Text(Links,FText::FromString(Status+Label));
   continue;
  }
  Links.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,2)
  [
   SNew(SButton).Text(FText::FromString(TEXT("Open in Bestiary  |  ")+Label))
   .OnClicked_Lambda([Target]()
   {
    const auto Candidates=ResolveEncounterCreature(Target);
    if (Candidates.Num()==1)
    { FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenEncounterCreature(Candidates[0]); }
    return FReply::Handled();
   })
  ];
 }
}

namespace
{
 FString EncounterBand(int32 Minimum,int32 Maximum)
 {
  return Minimum==Maximum?FString::FromInt(Minimum):FString::Printf(TEXT("%d\u2013%d"),Minimum,Maximum);
 }

}

void SDnd5eEncounterBrowser::Overview(SVerticalBox& Box)
{
 const auto& Record=Selection->Record;
 for (const auto& Table:Record.Tables)
 {
  FString Title=Table.Caption.IsEmpty()?Record.Header.DisplayName:Table.Caption;
  if (!Table.CaptionPrefix.IsEmpty()) { Title=Table.CaptionPrefix+TEXT(" ")+Title; }
  if (!Table.CaptionSuffix.IsEmpty()) { Title+=TEXT("  |  ")+Table.CaptionSuffix; }
  if (Table.MinLevel>0) { Title+=TEXT("  |  Levels ")+EncounterBand(Table.MinLevel,Table.MaxLevel); }
  if (Table.Page>0) { Title+=FString::Printf(TEXT("  |  p. %d"),Table.Page); }
  Heading(Box,Title+TEXT("  |  ")+Table.DiceExpression);
  if (Table.bRollAttitude) { Fact(Box,TEXT("Attitude"),TEXT("This table includes attitudes.")); }
  for (const auto& Row:Table.Rows)
  {
   const FString Range=EncounterBand(Row.Minimum,Row.Maximum)+(Row.bPercentileZero?TEXT(" (00)"):TEXT(""));
   Fact(Box,*Range,Dnd5eBrowserText::FormatRichInlines(Row.Result).ToString(),true);
   if (!Row.Attitude.IsEmpty()) { Fact(Box,TEXT("Attitude"),Dnd5eBrowserText::FormatRichInlines(Row.Attitude).ToString(),true); }
  }
  for (const auto& Note:Table.Footnotes)
  { Fact(Box,TEXT("Note"),Dnd5eBrowserText::FormatRichInlines(Note.Text).ToString(),true); }
 }
}
