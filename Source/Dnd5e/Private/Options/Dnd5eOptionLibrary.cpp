#include "Options/Dnd5eOptionLibrary.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eTags.h"
namespace
{
 void Collect(const FDnd5eRecordHeader& Header,const TArray<FDnd5eContentBlock>& Blocks,const FString& Prefix,UDnd5eOptionCatalogObject* Catalog,FDnd5eOptionReferenceReport& Out)
 {
  FDnd5eSpell Proxy;Proxy.Header=Header;Proxy.Description=Blocks;TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
  if (!UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Refs,Issues)) { Out.bCollected=false; }Out.Diagnostics.Append(Issues);
  for (const auto& Ref:Refs)
  {
   const auto& R=Ref.Reference;const auto Category=R.bHasTargetSelector?R.TargetSelector.Category:R.TargetRecordId.Category;if (!Dnd5e::Options::IsCategory(Category)) { continue; }
   auto& Row=Out.Resolutions.AddDefaulted_GetRef();Row.ContentPath=Prefix+Ref.ContentPath.RightChop(FString(TEXT("/Description")).Len());Row.Selector=R.TargetSelector;FDnd5eCharacterOption Value;Row.Status=Catalog->ResolveReference(Header.RecordId.DatasetNamespace,R,Value,Row.Candidates);
  }
 }
 void Progressions(const FDnd5eRecordHeader& Header,const TArray<FDnd5eGrantProgression>& Values,UDnd5eOptionCatalogObject* Catalog,FDnd5eOptionReferenceReport& Out)
 {
  for (int32 I=0;I<Values.Num();++I) { for (int32 J=0;J<Values[I].Steps.Num();++J) { for (int32 K=0;K<Values[I].Steps[J].Required.Num();++K)
  {
   auto& R=Out.Resolutions.AddDefaulted_GetRef();R.ContentPath=FString::Printf(TEXT("/GrantProgressions/%d/Steps/%d/Required/%d"),I,J,K);R.Selector=Values[I].Steps[J].Required[K];R.Status=Catalog->MatchSelector(Header.RecordId.DatasetNamespace,R.Selector,R.Candidates);
  } } }
 }
 FDnd5eOptionReferenceReport Start(UDnd5eOptionCatalogObject* Catalog)
 {
  FDnd5eOptionReferenceReport R;R.bCollected=IsValid(Catalog);if (!R.bCollected) { auto& D=R.Diagnostics.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;D.Code=TEXT("Dnd5e.Options.InvalidCatalog");D.Message=TEXT("Supply a valid option catalog."); }return R;
 }
}
FDnd5eOptionReferenceReport UDnd5eOptionLibrary::ReportClassReferences(UDnd5eOptionCatalogObject* Catalog,const FDnd5eClassRecord& Owner)
{
 auto R=Start(Catalog);if (!R.bCollected) { return R; }Collect(Owner.Header,Owner.Description,TEXT("/Description"),Catalog,R);Collect(Owner.Header,Owner.LevelTables,TEXT("/LevelTables"),Catalog,R);
 Collect(Owner.Header,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Catalog,R);Progressions(Owner.Header,Owner.GrantProgressions,Catalog,R);return R;
}
FDnd5eOptionReferenceReport UDnd5eOptionLibrary::ReportOptionReferences(UDnd5eOptionCatalogObject* Catalog,const FDnd5eCharacterOption& Owner)
{
 auto R=Start(Catalog);if (!R.bCollected) { return R; }Collect(Owner.Header,Owner.Description,TEXT("/Description"),Catalog,R);Collect(Owner.Header,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Catalog,R);Progressions(Owner.Header,Owner.GrantProgressions,Catalog,R);
 for (int32 I=0;I<Owner.Prerequisites.Num();++I) { for (int32 J=0;J<Owner.Prerequisites[I].AllOf.Num();++J) { for (int32 K=0;K<Owner.Prerequisites[I].AllOf[J].Choices.Num();++K)
 { const auto& S=Owner.Prerequisites[I].AllOf[J].Choices[K].Selector;if (!Dnd5e::Options::IsCategory(S.Category)) { continue; }auto& X=R.Resolutions.AddDefaulted_GetRef();X.ContentPath=FString::Printf(TEXT("/Prerequisites/%d/AllOf/%d/Choices/%d"),I,J,K);X.Selector=S;X.Status=Catalog->MatchSelector(Owner.Header.RecordId.DatasetNamespace,S,X.Candidates); } } }return R;
}
