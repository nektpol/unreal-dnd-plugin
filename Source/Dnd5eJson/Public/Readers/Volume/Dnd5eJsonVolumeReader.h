// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Volume/Dnd5eVolumeRecord.h"
#include "Readers/Dnd5eJsonDocument.h"
#include "Readers/Dnd5eJsonReadStatus.h"
#include "Diagnostics/Dnd5eDiagnostic.h"
#include "Dnd5eJsonVolumeReader.generated.h"
USTRUCT(BlueprintType)
struct DND5EJSON_API FDnd5eJsonVolumeReadResult
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Volume") EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Volume") TArray<FDnd5eVolumeRecord> Records;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Volume") TArray<FDnd5eDiagnostic> Diagnostics;
};
class DND5EJSON_API FDnd5eJsonVolumeReader
{
public:
 static FDnd5eJsonVolumeReadResult ReadDirectory(const FString& DatasetRoot,const FString& DatasetNamespace);
 static bool ReadPassage(const FString& Text,const FString& Namespace,const FString& Source,const FString& File,const FString& Pointer,TArray<FDnd5eInlineContent>& Out);
 static FDnd5eJsonVolumeReadResult ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents);
};
