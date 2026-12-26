// Developed by Neko Creative Technologies
#include "Volume/Dnd5eVolumeLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"

namespace Dnd5e::Volume
{
 bool IsCategory(FGameplayTag Kind)
 {
  return Kind==Dnd5e::Document::Kind::Book||Kind==Dnd5e::Document::Kind::Adventure;
 }

 bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Identity,FDnd5eRecordId& Out)
 {
  Out={};
  if (!IsCategory(Identity.Category)) { return false; }
  return Dnd5e::PublicationLookup::MakeId(Namespace,Identity,Out,Identity.Category,TEXT("dnd5e:volume:v1:"));
 }

 int32 FindHeading(const FDnd5eVolumeChapter& Chapter,const FString& Title,int32 Occurrence)
 {
  if (Title.IsEmpty()||Occurrence < -1) { return INDEX_NONE; }
  int32 Seen=0;
  for (int32 I=0;I<Chapter.Nodes.Num();++I)
  {
   const auto& Node=Chapter.Nodes[I];
   if (Node.Title.Equals(Title,ESearchCase::IgnoreCase)&&(Occurrence<0||Occurrence==Seen++)) { return I; }
  }
  return INDEX_NONE;
 }

 bool ContainsPoint(const FDnd5eVolumeRegion& Region,FVector2D Point)
 {
  if (Point.ContainsNaN()||Region.Points.Num()<3) { return false; }
  bool Inside=false;
  for (int32 I=0,J=Region.Points.Num()-1;I<Region.Points.Num();J=I++)
  {
   const auto& A=Region.Points[J];
   const auto& B=Region.Points[I];
   if ((A.Y>Point.Y)!=(B.Y>Point.Y)&&Point.X<(B.X-A.X)*(Point.Y-A.Y)/(B.Y-A.Y)+A.X) { Inside=!Inside; }
  }
  return Inside;
 }
}

bool UDnd5eVolumeLibrary::IsVolumeMap(const FDnd5eVolumeImage& Image)
{
 return Image.ImageType==TEXT("map")||Image.ImageType==TEXT("mapPlayer")||!Image.Regions.IsEmpty();
}

bool UDnd5eVolumeLibrary::HitTestVolumeMap(const FDnd5eVolumeImage& Image,FVector2D Point,FDnd5eVolumeRegion& Out)
{
 Out={};
 if (Point.X<0||Point.Y<0||Point.X>Image.Width||Point.Y>Image.Height) { return false; }
 for (const auto& Region:Image.Regions)
 {
  if (Dnd5e::Volume::ContainsPoint(Region,Point)) { Out=Region;return true; }
 }
 return false;
}
