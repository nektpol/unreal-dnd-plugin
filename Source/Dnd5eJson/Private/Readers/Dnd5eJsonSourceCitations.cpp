#include "Readers/Dnd5eJsonReaderInternal.h"

namespace Dnd5eJsonReader
{
 bool ReadSourceCitations(const FJsonObject& Object, const TCHAR* Field, const FString& Pointer, TArray<FDnd5eRecordProvenance>& Out, FReadState& State)
 {
  const auto Value = FindExactField(Object, Field); if (!Value) { return true; }
  const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
  if (!RequireArray(Value, AppendPointer(Pointer, Field), Rows, State)) { return false; }
  for (int32 Index = 0; Index < Rows->Num(); ++Index)
  {
   const FString RowPointer = AppendPointer(AppendPointer(Pointer, Field), FString::FromInt(Index));
   TSharedPtr<FJsonObject> Citation; FDnd5eRecordProvenance Origin;
   if (!RequireObject((*Rows)[Index], RowPointer, Citation, State) || !ReadRequiredString(*Citation, TEXT("source"), RowPointer, Origin.SourceId, State) ||
    !ValidateIdentityText(Origin.SourceId, AppendPointer(RowPointer, TEXT("source")), State)) { return false; }
   if (const auto Page = FindExactField(*Citation, TEXT("page"))) { if (!ReadPage(Page, AppendPointer(RowPointer, TEXT("page")), Origin.Page, State)) { return false; } }
   const auto Location = MakeContentMetadata(RowPointer, State);
   Origin.RelativeFilePath = Location.RelativeFilePath; Origin.JsonPointer = Location.JsonPointer;
   if (!SerializeValue((*Rows)[Index], Origin.AdditionalMetadataJson, RowPointer, State)) { return false; }
   Out.Add(MoveTemp(Origin));
  }
  return true;
 }

}
