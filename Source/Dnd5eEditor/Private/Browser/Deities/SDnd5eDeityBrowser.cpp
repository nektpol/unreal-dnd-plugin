// Developed by Neko Creative Technologies
#include "Browser/Deities/SDnd5eDeityBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Settings/Deities/Dnd5eEditorDeityDatasetSettings.h"
#include "Subsystems/Deities/Dnd5eEditorDeityDatasetSubsystem.h"
#include "Deities/Dnd5eDeityLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Publications/Dnd5ePublicationArtwork.h"
#include "Dnd5eTags.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"

using namespace Dnd5eBrowserContent;
void SDnd5eDeityBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eDeityBrowserSelection>());
 ConstructBrowser(TEXT("Load deities"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadDeityDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenDeityDatasetSettings();return FReply::Handled();}),TEXT("Overview"));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorDeityDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eDeityBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eDeityBrowser::~SDnd5eDeityBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eDeityCatalogObject* SDnd5eDeityBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eDeityBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect deities.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d deities"),Rows.Num(),AllRows.Num()));
}
void SDnd5eDeityBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT("")))
  {
   FDnd5eDeityRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=UDnd5eDeityLibrary::GetPantheon(R.Identity);
   AllRows.Add(Row);
  }
 }
}
void SDnd5eDeityBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eDeityLibrary::CollectDeityReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 Related(*Pages[2],Refs);
 AddRelations(Refs,R.AdditionalSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}

namespace Dnd5eDeityBrowser
{
 FString AlignmentLabel(const FGameplayTagContainer& Tags)
 {
  using namespace Dnd5e::Alignment;
  if (Tags.IsEmpty()) { return {}; }
  if (Tags.HasTagExact(Unaligned)) { return TEXT("Unaligned"); }
  if (Tags.Num()==1) { return TEXT("Neutral"); }
  FString Label=Tags.HasTagExact(Lawful)?TEXT("Lawful"):Tags.HasTagExact(Chaotic)?TEXT("Chaotic"):TEXT("Neutral");
  return Label+(Tags.HasTagExact(Good)?TEXT(" good"):Tags.HasTagExact(Evil)?TEXT(" evil"):TEXT(" neutral"));
 }

 void Fact(SVerticalBox& Box,const TCHAR* Label,const FString& Value,bool bRich=false)
 {
  if (Value.IsEmpty()) { return; }
  const FString Markup=FString(TEXT("<ContentBold>"))+Label+TEXT("</>  ")+(bRich?Value:Dnd5eBrowserText::EscapeRichText(Value));
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)
   [SNew(SRichTextBlock).Text(FText::FromString(Markup)).AutoWrapText(true)
    .TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText"))).DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles())];
 }
}

void SDnd5eDeityBrowser::Overview(SVerticalBox& Box)
{
 using namespace Dnd5eDeityBrowser;
 const auto& R=Selection->Record;
 FString Group=UDnd5eDeityLibrary::GetPantheon(R.Identity);
 if (!R.Category.IsEmpty()) { Group+=TEXT("  •  ")+R.Category; }
 Box.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(STextBlock).Text(FText::FromString(Group))
  .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12)).ColorAndOpacity(Blue).AutoWrapText(true)];
 if (!R.Title.IsEmpty())
 {
  Box.AddSlot().AutoHeight().Padding(0,0,0,7)[SNew(STextBlock).Text(FText::FromString(R.Title))
   .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).AutoWrapText(true)];
 }
 Fact(Box,TEXT("Also known as"),FString::Join(R.Header.Aliases,TEXT(", ")));
 Fact(Box,TEXT("Alignment"),AlignmentLabel(R.Alignment));
 Fact(Box,TEXT("Domains"),FString::Join(R.Domains,TEXT(", ")));
 Fact(Box,TEXT("Province"),R.Province);
 Fact(Box,TEXT("Plane"),R.Plane);
 Fact(Box,TEXT("Worshipers"),R.Worshipers);
 if (!R.Symbol.IsEmpty()) { Fact(Box,TEXT("Symbol"),Dnd5eBrowserText::FormatRichInlines(R.Symbol).ToString(),true); }
 if (R.Piety!=EDnd5eDataAvailability::Unknown)
 { Fact(Box,TEXT("Piety"),R.Piety==EDnd5eDataAvailability::Present?TEXT("Yes"):TEXT("No")); }
 if (R.ExtensionOf.Category.IsValid()) { Fact(Box,TEXT("Extends"),R.ExtensionOf.Name+TEXT("  •  ")+R.ExtensionOf.SourceId); }
 if (!R.Description.IsEmpty()) { Heading(Box,TEXT("Lore"));Content(Box,R.Description); }
}

void SDnd5eDeityBrowser::BuildImages(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 const FString Root=GetDefault<UDnd5eEditorDeityDatasetSettings>()->ArtworkRoot.Path;
 if (R.SymbolImage.Kind.IsValid())
 {
  Heading(Box,TEXT("Holy symbol"));
  Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery({R.SymbolImage},Root)];
 }
 TArray<FDnd5eContentBlock> Plates;
 Dnd5ePublicationArtwork::Illustrations(R.Description,Plates);
 if (!Plates.IsEmpty())
 {
  Heading(Box,TEXT("Illustrations"));
  Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(Plates,Root)];
 }
 else if (!R.SymbolImage.Kind.IsValid()) { Text(Box,FText::FromString(TEXT("No artwork supplied for this deity."))); }
}

void SDnd5eDeityBrowser::Related(SVerticalBox& Box,const TArray<FDnd5eContentReferenceOccurrence>& Refs)
{
 const auto& R=Selection->Record;
 const auto Printings=Catalog()->FindRelatedPrintings(R.Header.RecordId);
 if (!R.ReprintAlias.IsEmpty()) { Dnd5eDeityBrowser::Fact(Box,TEXT("Reprint alias"),R.ReprintAlias); }
 if (!Printings.IsEmpty()) { Heading(Box,TEXT("Related printings")); }
 for (const auto& Id:Printings)
 {
  FDnd5eDeityRecord Other;if (!Catalog()->TryGetRecord(Id,Other)) { continue; }
  const FString Label=Other.Header.DisplayName+TEXT("  •  ")+UDnd5eDeityLibrary::GetPantheon(Other.Identity)+TEXT("  •  ")+Dnd5eBrowserText::FormatSource(Other.Header).ToString();
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SButton).OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})
   [SNew(STextBlock).Text(FText::FromString(Label)).AutoWrapText(true)]];
 }
 auto* Rewards=Session->GetRewardCatalog();TSet<FDnd5eRecordId> Seen;
 for (const auto& Link:Refs)
 {
  if (Link.Reference.TargetSelector.Category!=Dnd5e::Category::Reward) { continue; }
  if (!Rewards)
  {
   Text(Box,FText::FromString(TEXT("Enable Load Rewards in Dataset settings and reload to preview linked rewards.")));break;
  }
  FDnd5eReward Reward;TArray<FDnd5eRecordId> Candidates;
  if (Rewards->ResolveReference(R.Header.RecordId.DatasetNamespace,Link.Reference,Reward,Candidates)!=EDnd5eOptionMatchStatus::Matched||
      Seen.Contains(Reward.Header.RecordId)) { continue; }
  Seen.Add(Reward.Header.RecordId);
  Heading(Box,Reward.Header.DisplayName);
  Text(Box,FText::FromString(Reward.RewardType+TEXT("  •  ")+Dnd5eBrowserText::FormatSource(Reward.Header).ToString()));
  Content(Box,Reward.Description);
  if (!Reward.AdditionalSpells.IsEmpty()) { Text(Box,Dnd5eClassBrowserDetails::SpellGrants(Reward.AdditionalSpells)); }
 }
}
