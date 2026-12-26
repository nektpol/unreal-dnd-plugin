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

 FString NormalizeHeading(const FString& Title)
 {
  FString Key;
  Key.Reserve(Title.Len());
  bool bSpace=false;
  for (TCHAR Ch:Title)
  {
   if (FChar::IsWhitespace(Ch)) { bSpace=!Key.IsEmpty();continue; }
   if (bSpace) { Key.AppendChar(TEXT(' '));bSpace=false; }
   if (Ch==TEXT('\u2018')||Ch==TEXT('\u2019')) { Ch=TEXT('\''); }
   if (Ch==TEXT('\u2010')||Ch==TEXT('\u2011')||Ch==TEXT('\u2013')||Ch==TEXT('\u2014')) { Ch=TEXT('-'); }
   Key.AppendChar(FChar::ToLower(Ch));
  }
  Key.RemoveFromEnd(TEXT("."),ESearchCase::CaseSensitive);
  Key.TrimEndInline();
  return Key;
 }

 static bool MatchesLeadReference(const FDnd5eVolumeNode& Node,const FString& Key)
 {
  if (Node.Kind!=TEXT("text")) { return false; }
  const FString Text=Node.Text.TrimStart();
  for (const TCHAR* Prefix:{TEXT("{@race "),TEXT("{@creature "),TEXT("{@item "),TEXT("{@spell ")})
  {
   if (!Text.StartsWith(Prefix,ESearchCase::CaseSensitive)) { continue; }
   const int32 Start=FCString::Strlen(Prefix);
   const int32 End=Text.Find(TEXT("}"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
   if (End==INDEX_NONE) { return false; }
   const int32 Pipe=Text.Find(TEXT("|"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
   return NormalizeHeading(Text.Mid(Start,((Pipe!=INDEX_NONE&&Pipe<End)?Pipe:End)-Start))==Key;
  }
  return false;
 }

 static int32 FindAlphabeticMonsterRange(const FDnd5eVolumeChapter& Chapter,const FString& Key)
 {
  const FString Prefix=TEXT("monsters (");
  if (!Key.StartsWith(Prefix,ESearchCase::CaseSensitive)||!Key.EndsWith(TEXT(")"))) { return INDEX_NONE; }
  const FString Range=Key.Mid(Prefix.Len(),Key.Len()-Prefix.Len()-1);
  if (Range.Len()!=3||Range[1]!=TEXT('-')||Range[0]<TEXT('a')||Range[2]>TEXT('z')||Range[0]>Range[2]) { return INDEX_NONE; }
  return Chapter.Nodes.IndexOfByPredicate([&](const FDnd5eVolumeNode& Node)
  {
   if (Node.Parent!=0||Node.Kind!=TEXT("statblock")||!Node.Text.StartsWith(TEXT("creature  "))||Node.Title.IsEmpty()) { return false; }
   const TCHAR Initial=FChar::ToLower(Node.Title[0]);
   return Initial>=Range[0]&&Initial<=Range[2];
  });
 }

 int32 FindHeadingFallback(const FDnd5eVolumeChapter& Chapter,const FDnd5eVolumeHeading& Heading)
 {
  if (Heading.Index>0) { return INDEX_NONE; }
  const FString Key=NormalizeHeading(Heading.Text);
  if (Key.IsEmpty()) { return INDEX_NONE; }
  int32 Match=INDEX_NONE;
  int32 StatblockMatch=INDEX_NONE;
  bool bAmbiguous=false;
  bool bStatblockAmbiguous=false;
  int32 Lead=INDEX_NONE;
  bool bLeadAmbiguous=false;
  for (int32 Index=0;Index<Chapter.Nodes.Num();++Index)
  {
   const auto& Node=Chapter.Nodes[Index];
   if (Node.Title.IsEmpty())
   {
    if (!Heading.bStatblock&&MatchesLeadReference(Node,Key))
    {
     bLeadAmbiguous|=Lead!=INDEX_NONE;
     Lead=Index;
    }
    continue;
   }
   const FString NodeKey=NormalizeHeading(Node.Title);
   bool bMatches=Key==NodeKey;
   const bool bStatblock=Node.Kind==TEXT("statblock")||Node.Kind==TEXT("statblockInline");
   if (!bMatches&&bStatblock&&Node.Text.StartsWith(TEXT("class  "),ESearchCase::CaseSensitive))
   {
    bMatches=Key==TEXT("class: ")+NodeKey;
   }
   if (!bMatches&&Chapter.Images.IsValidIndex(Node.ImageIndex)&&
       UDnd5eVolumeLibrary::IsVolumeMap(Chapter.Images[Node.ImageIndex]))
   {
    for (const TCHAR* Suffix:{TEXT(" (infernal map)"),TEXT(" (normal map)"),TEXT(" (player map)"),TEXT(" (gm map)")})
    {
     if (NodeKey.EndsWith(Suffix,ESearchCase::CaseSensitive)&&NodeKey.LeftChop(FCString::Strlen(Suffix))==Key)
     {
      bMatches=true;
      break;
     }
    }
   }
   if (!bMatches) { continue; }
   int32& Destination=bStatblock?StatblockMatch:Match;
   bool& Ambiguous=bStatblock?bStatblockAmbiguous:bAmbiguous;
   Ambiguous|=Destination!=INDEX_NONE;
   Destination=Index;
  }
  if (Heading.bStatblock) { return bStatblockAmbiguous?INDEX_NONE:StatblockMatch; }
  if (Match!=INDEX_NONE) { return bAmbiguous?INDEX_NONE:Match; }
  if (StatblockMatch!=INDEX_NONE) { return bStatblockAmbiguous?INDEX_NONE:StatblockMatch; }
  if (Lead!=INDEX_NONE) { return bLeadAmbiguous?INDEX_NONE:Lead; }
  return FindAlphabeticMonsterRange(Chapter,Key);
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
