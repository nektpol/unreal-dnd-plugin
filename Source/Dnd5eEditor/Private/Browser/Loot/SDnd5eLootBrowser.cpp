// Developed by Neko Creative Technologies
#include "Browser/Loot/SDnd5eLootBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/Loot/Dnd5eEditorLootDatasetSubsystem.h"
#include "Loot/Dnd5eLootLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Dnd5eTags.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eLootBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eLootBrowserSelection>());
 ConstructBrowser(TEXT("Load loot"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadLootDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenLootDatasetSettings();return FReply::Handled();}),TEXT("Treasure"),false);
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorLootDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eLootBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eLootBrowser::~SDnd5eLootBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eLootCatalogObject* SDnd5eLootBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eLootBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect loot.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d treasure records"),Rows.Num(),AllRows.Num()));
}
void SDnd5eLootBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eLootKind::Unspecified))
  {
   FDnd5eLootRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=Dnd5e::Loot::KindLabel(R.Kind);
   if (!R.TableCode.IsEmpty()) { Row->Kind+=TEXT("  |  ")+R.TableCode; }
   Row->Name=Row->Kind+TEXT("  -  ")+R.Header.DisplayName;
   AllRows.Add(Row);
  }
 }
}
void SDnd5eLootBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eLootLibrary::CollectLootReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,{},[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}

namespace
{
 FString LootBand(int32 Minimum,int32 Maximum)
 {
  return Minimum==Maximum?FString::FromInt(Minimum):FString::Printf(TEXT("%d\u2013%d"),Minimum,Maximum);
 }

 void ShowCoins(SVerticalBox& Box,const TArray<FDnd5eLootCurrency>& Values)
 {
  static const TCHAR* Units[]={TEXT(""),TEXT("cp"),TEXT("sp"),TEXT("ep"),TEXT("gp"),TEXT("pp")};
  TArray<FString> Parts;
  for (const auto& Coin:Values)
  {
   const int32 Index=static_cast<int32>(Coin.Coin);
   if (Index>0&&Index<UE_ARRAY_COUNT(Units)) { Parts.Add(Coin.Amount.Expression+TEXT(" ")+Units[Index]); }
  }
  if (!Parts.IsEmpty()) { Fact(Box,TEXT("Coins"),FString::Join(Parts,TEXT(", "))); }
 }

 void ShowGrants(SVerticalBox& Box,const TArray<FDnd5eLootGrant>& Grants)
 {
  for (const auto& G:Grants)
  {
   FString Amount=G.Amount.Expression;
   if (G.Kind==EDnd5eLootKind::Gems||G.Kind==EDnd5eLootKind::ArtObjects) { Amount+=TEXT(" at ")+G.TableCode+TEXT(" gp each"); }
   if (G.Kind==EDnd5eLootKind::MagicItems)
   { Amount+=G.TableCode==TEXT("randomByLevel")?TEXT(" by level"):TEXT(" from table ")+G.TableCode; }
   if (!G.TypeTable.IsEmpty()) { Amount=G.Amount.Expression+TEXT(" using the following d100 table"); }
   Fact(Box,*Dnd5e::Loot::KindLabel(G.Kind),Amount);
   for (const auto& Type:G.TypeTable)
   {
    FString Value=Type.Code;
    if (G.Kind!=EDnd5eLootKind::MagicItems) { Value+=TEXT(" gp"); }
    if (!Type.Rarity.IsEmpty()) { Value+=TEXT("  |  Alternative: ")+Type.Tier+TEXT(" ")+Type.Rarity; }
    Fact(Box,*LootBand(Type.Minimum,Type.Maximum),Value);
   }
  }
 }

 void ShowResult(SVerticalBox& Box,const FDnd5eLootEntry& Entry,const FString& Label)
 {
  const auto& Choice=Entry.Choice;
  if (!Entry.Label.IsEmpty()) { Fact(Box,*Label,Dnd5eBrowserText::FormatRichInlines(Entry.Label).ToString(),true); }
  else if (Choice.Kind==EDnd5eLootChoiceKind::None) { Fact(Box,*Label,TEXT("No extra treasure")); }
  if (Entry.SpellLevel>=0) { Fact(Box,TEXT("Spell level"),FString::FromInt(Entry.SpellLevel)); }
  if (Choice.Kind==EDnd5eLootChoiceKind::None) { return; }
  FString Mode;
  switch (Choice.Kind)
  {
   case EDnd5eLootChoiceKind::Items:Mode=TEXT("Choose an item");break;
   case EDnd5eLootChoiceKind::Generic:Mode=TEXT("Generic item");break;
   case EDnd5eLootChoiceKind::Group:Mode=TEXT("Item group");break;
   case EDnd5eLootChoiceKind::Matching:Mode=TEXT("Match rarity");break;
   default:return;
  }
  TArray<FString> Options;
  for (const auto& Item:Choice.Items) { Options.Add(Item.bHasSource?Item.Name+TEXT(" (")+Item.SourceId+TEXT(")"):Item.Name); }
  const FString Prefix=Entry.Label.IsEmpty()?Label+TEXT("  ")+Mode:Mode;
  Fact(Box,*Prefix,Options.IsEmpty()?Choice.Rarity:FString::Join(Options,TEXT(", ")));
 }
}

void SDnd5eLootBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 Fact(Box,TEXT("Treasure"),Dnd5e::Loot::KindLabel(R.Kind));
 if (R.CrMin>=0) { Fact(Box,TEXT("Challenge rating"),LootBand(R.CrMin,R.CrMax)); }
 if (R.ValueGp>0) { Fact(Box,TEXT("Value per piece"),FString::FromInt(R.ValueGp)+TEXT(" gp")); }
 if (!R.TableCode.IsEmpty()) { Fact(Box,TEXT("Table"),R.TableCode); }
 if (!R.BaseCoins.IsEmpty()||!R.BaseGrants.IsEmpty())
 {
  Heading(Box,TEXT("Base treasure"));
  ShowCoins(Box,R.BaseCoins);
  ShowGrants(Box,R.BaseGrants);
 }
 if (R.Rows.IsEmpty()) { return; }
 const bool bHoard=R.Kind==EDnd5eLootKind::Hoard;
 const int32 Sides=R.Rows.Last().Result.Maximum;
 Heading(Box,FString::Printf(TEXT("%sd%d"),bHoard?TEXT("Additional treasure  |  "):TEXT(""),Sides));
 for (const auto& Row:R.Rows)
 {
  const auto& Entry=Row.Result;
  const FString Band=LootBand(Entry.Minimum,Entry.Maximum);
  if (!Row.Coins.IsEmpty()||!Row.Grants.IsEmpty())
  {
   Heading(Box,Band);
   ShowCoins(Box,Row.Coins);
   ShowGrants(Box,Row.Grants);
  }
  else { ShowResult(Box,Entry,Band); }
  if (Row.Subtable.IsEmpty()) { continue; }
  Fact(Box,TEXT("Subtable"),FString::Printf(TEXT("d%d"),Row.Subtable.Last().Maximum));
  for (const auto& Sub:Row.Subtable) { ShowResult(Box,Sub,TEXT("    ")+LootBand(Sub.Minimum,Sub.Maximum)); }
 }
}
