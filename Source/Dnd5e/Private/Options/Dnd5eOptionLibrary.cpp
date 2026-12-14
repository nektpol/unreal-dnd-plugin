#include "Options/Dnd5eOptionLibrary.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Dnd5eTags.h"
namespace
{
 void ResolveOptions(const FDnd5eRecordHeader& Header,const TArray<FDnd5eContentReferenceOccurrence>& Refs,
  UDnd5eOptionCatalogObject* Catalog,FDnd5eOptionReferenceReport& Out)
 {
  for (const auto& Ref:Refs)
  {
   const auto& R=Ref.Reference;
   const auto Category=R.bHasTargetSelector?R.TargetSelector.Category:R.TargetRecordId.Category;
   if (!Dnd5e::Options::IsCategory(Category)) { continue; }
   auto& Row=Out.Resolutions.AddDefaulted_GetRef();
   Row.ContentPath=Ref.ContentPath;
   Row.Selector=R.TargetSelector;FDnd5eCharacterOption Value;
   Row.Status=Catalog->ResolveReference(Header.RecordId.DatasetNamespace,R,Value,Row.Candidates);
  }
 }
 FDnd5eOptionReferenceReport Start(UDnd5eOptionCatalogObject* Catalog)
 {
  FDnd5eOptionReferenceReport R;R.bCollected=IsValid(Catalog);if (!R.bCollected) { auto& D=R.Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;D.Code=TEXT("Dnd5e.Options.InvalidCatalog");D.Message=TEXT("Supply a valid option catalog."); }return R;
 }
}
bool UDnd5eOptionLibrary::CollectOptionReferences(const FDnd5eCharacterOption& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Options::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid option identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)||
     !CollectRequirements(Owner,Out,Diagnostics)||!CollectProgressions(Owner,Out,Diagnostics)||
     !CollectSpellGrantsAndReprints(Owner,Out,Diagnostics)) { return false; }
 if (Owner.bIsGeneratedVersion)
 {
  const auto& Parent=Owner.VersionParent;
  if (Out.Num()>=Limit||Parent.DatasetNamespace!=Id.DatasetNamespace||Parent.Category!=Id.Category||Parent==Id||Parent.SourceKey.IsEmpty())
  { return CollectionFailure(Owner,TEXT("/VersionParent"),TEXT("Invalid option parent."),Diagnostics); }
  auto& Occurrence=Out.AddDefaulted_GetRef();
  Occurrence.ContentPath=TEXT("/VersionParent");
  Occurrence.Reference.bHasTargetRecordId=true;Occurrence.Reference.TargetRecordId=Parent;
 }
 Occurrences=MoveTemp(Out);return true;
}
FDnd5eOptionReferenceReport UDnd5eOptionLibrary::ReportClassReferences(UDnd5eOptionCatalogObject* Catalog,const FDnd5eClassRecord& Owner)
{
 using namespace Dnd5e::DeclarationReferences;
 auto R=Start(Catalog);if (!R.bCollected) { return R; }
 TArray<FDnd5eContentReferenceOccurrence> Refs;
 R.bCollected=Blocks(Owner,Owner.Description,TEXT("/Description"),Refs,R.Diagnostics)&&
  Blocks(Owner,Owner.LevelTables,TEXT("/LevelTables"),Refs,R.Diagnostics)&&
  Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Refs,R.Diagnostics)&&
  CollectProgressions(Owner,Refs,R.Diagnostics);
 if (R.bCollected) { ResolveOptions(Owner.Header,Refs,Catalog,R); }
 return R;
}
FDnd5eOptionReferenceReport UDnd5eOptionLibrary::ReportOptionReferences(UDnd5eOptionCatalogObject* Catalog,const FDnd5eCharacterOption& Owner)
{
 auto R=Start(Catalog);if (!R.bCollected) { return R; }
 TArray<FDnd5eContentReferenceOccurrence> Refs;
 R.bCollected=CollectOptionReferences(Owner,Refs,R.Diagnostics);
 if (R.bCollected)
 {
  // The browser presents lineage and reprint destinations separately.
  Refs.RemoveAll([](const auto& Ref){return Ref.ContentPath==TEXT("/VersionParent")||Ref.ContentPath.StartsWith(TEXT("/ReprintSelectors/"));});
  ResolveOptions(Owner.Header,Refs,Catalog,R);
 }
 return R;
}
