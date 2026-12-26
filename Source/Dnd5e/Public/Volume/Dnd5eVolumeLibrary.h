// Developed by Neko Creative Technologies
#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Volume/Dnd5eVolumeRecord.h"
#include "Dnd5eVolumeLibrary.generated.h"

UCLASS()
class DND5E_API UDnd5eVolumeLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Volume")
 static bool HitTestVolumeMap(const FDnd5eVolumeImage& Image,FVector2D Point,FDnd5eVolumeRegion& Out);
 UFUNCTION(BlueprintPure, Category="Dnd5e|Volume")
 static bool IsVolumeMap(const FDnd5eVolumeImage& Image);
};
