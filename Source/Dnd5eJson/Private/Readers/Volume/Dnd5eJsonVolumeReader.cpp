// Developed by Neko Creative Technologies
#include "Readers/Volume/Dnd5eJsonVolumeReader.h"
#include "Catalog/Volume/Dnd5eVolumeCatalog.h"
#include "Readers/Dnd5eJsonPublicationReader.h"
#include "Readers/Dnd5eJsonLocalDocuments.h"
#include "Dnd5eTags.h"
#include "Readers/Dnd5eJsonPublicationFields.h"

#include "Volume/Dnd5eVolumeLibrary.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace Dnd5eJsonReader::Volume
{
 using namespace PublicationFields;

 using JsonObject=TSharedPtr<FJsonObject>;

 static bool Invalid(const FString& At,FReadState& S,const TCHAR* Reason)
 {
  return Fail(S,Codes::InvalidFieldValue,At,Reason);
 }

 using Volume=FDnd5eVolumeRecord;
 using Chapter=FDnd5eVolumeChapter;
 using Image=FDnd5eVolumeImage;
 using Array=TArray<Value>;

 static FString Str(const FJsonObject& O,const TCHAR* Key)
 {
  FString Out;
  O.TryGetStringField(Key,Out);
  return Out;
 }

 static FString Scalar(const Value& V)
 {
  FString Result;
  if (V&&V->Type!=EJson::Null) { V->TryGetString(Result); }
  return Result;
 }

 static bool ReadMedia(const FJsonObject& O,const TCHAR* Key,const FString& At,FDnd5eMediaReference& Media,FReadState& S)
 {
  JsonObject Ref;
  const auto P=AppendPointer(At,Key);
  if (!ReadRequiredObject(O,Key,At,Ref,S)||!Text(*Ref,TEXT("path"),P,Media.RelativePath,S)) { return false; }
  if (Str(*Ref,TEXT("type"))!=TEXT("internal")||!Dnd5eMedia::IsDatasetRelativePath(Media.RelativePath))
  { return Invalid(P,S,TEXT("Expected a safe internal artwork path.")); }
  Media.Kind=EDnd5eMediaReferenceKind::DatasetRelative;
  return true;
 }

 static bool ReadHeading(const Value& V,const FString& At,FDnd5eVolumeHeading& H,FReadState& S)
 {
  if (V->Type==EJson::String) { return GrantValues::Text(V,At,H.Text,S); }
  JsonObject O;
  if (!RequireObject(V,At,O,S)||!Text(*O,TEXT("header"),At,H.Text,S)||!ReadOptionalBool(*O,TEXT("statblock"),At,H.bStatblock,S)) { return false; }
  FString Token;
  if (FindExactField(*O,TEXT("depth"))&&!ReadRequiredInteger(*O,TEXT("depth"),At,0,64,H.Depth,Token,S)) { return false; }
  if (FindExactField(*O,TEXT("index"))&&!ReadRequiredInteger(*O,TEXT("index"),At,0,100000,H.Index,Token,S)) { return false; }
  H.Tag=Str(*O,TEXT("tag"));
  H.Uid=Str(*O,TEXT("uid"));
  H.Source=Str(*O,TEXT("source"));
  return true;
 }

 static bool ReadPrimary(const FJsonObject& O,const FString& At,Volume& R,FReadState& S)
 {
  R.Header.DisplayName=R.Identity.Name;
  R.SourceRecordJson=R.Header.Provenance[0].AdditionalMetadataJson;
  if (!Text(O,TEXT("id"),At,R.DocumentId,S)||!ReadMedia(O,TEXT("cover"),At,R.Cover,S)||
      !Text(O,TEXT("group"),At,R.Group,S)||!Text(O,TEXT("published"),At,R.Published,S)) { return false; }
  for (const TCHAR Ch:R.DocumentId)
  {
   if (!FChar::IsAlnum(Ch)&&Ch!=TEXT('-')&&Ch!=TEXT('_')) { return Invalid(At,S,TEXT("Invalid document code.")); }
  }
  const FString Folder=R.Identity.Category==Dnd5e::Document::Kind::Book?TEXT("book"):TEXT("adventure");
  R.BodyFile=Folder+TEXT("/")+Folder+TEXT("-")+R.DocumentId.ToLower()+TEXT(".json");
  R.Author=Str(O,TEXT("author"));
  R.Revised=Str(O,TEXT("revised"));
  R.ParentSource=Str(O,TEXT("parentSource"));
  R.CoverCredit=Str(O,TEXT("coverCredit"));
  R.Storyline=Str(O,TEXT("storyline"));
  FString Literal;
  if (FindExactField(O,TEXT("publishedOrder"))&&!ReadRequiredInteger(O,TEXT("publishedOrder"),At,0,100000,R.PublishedOrder,Literal,S)) { return false; }
  if (const auto V=FindExactField(O,TEXT("level")))
  {
   JsonObject Levels;
   const FString P=AppendPointer(At,TEXT("level"));
   if (!RequireObject(V,P,Levels,S)||!ReadRequiredInteger(*Levels,TEXT("start"),P,0,100,R.StartLevel,Literal,S)||
       !ReadRequiredInteger(*Levels,TEXT("end"),P,R.StartLevel,100,R.EndLevel,Literal,S)) { return false; }
  }
  if (!Strings(O,TEXT("alias"),At,R.Aliases,S)) { return false; }
  return Each(FindExactField(O,TEXT("contents")),AppendPointer(At,TEXT("contents")),S,[&](const Value& V,const FString& P)
  {
   JsonObject Obj;
   auto& C=R.Chapters.AddDefaulted_GetRef();
   if (!RequireObject(V,P,Obj,S)||!Text(*Obj,TEXT("name"),P,C.Title,S)) { return false; }
   if (const auto Ordinal=FindExactField(*Obj,TEXT("ordinal")))
   {
    JsonObject Label;
    const auto Root=AppendPointer(P,TEXT("ordinal"));
    if (!RequireObject(Ordinal,Root,Label,S)||!Text(*Label,TEXT("type"),Root,C.OrdinalType,S)) { return false; }
    C.Identifier=Scalar(FindExactField(*Label,TEXT("identifier")));
   }
   const auto Headings=FindExactField(*Obj,TEXT("headers"));
   return !Headings||Each(Headings,AppendPointer(P,TEXT("headers")),S,[&](const Value& Item,const FString& Path)
   { return ReadHeading(Item,Path,C.Headings.AddDefaulted_GetRef(),S); });
  });
 }

 static bool ReadImage(const FJsonObject& O,const FString& At,Image& M,FReadState& S)
 {
  FString Token;
  if (!ReadMedia(O,TEXT("href"),At,M.Resource,S)||
      !ReadRequiredInteger(O,TEXT("width"),At,1,1000000,M.Width,Token,S)||
      !ReadRequiredInteger(O,TEXT("height"),At,1,1000000,M.Height,Token,S)) { return false; }
  if (FindExactField(O,TEXT("hrefThumbnail"))&&!ReadMedia(O,TEXT("hrefThumbnail"),At,M.Thumbnail,S)) { return false; }
  M.ImageType=Str(O,TEXT("imageType"));
  M.Title=Str(O,TEXT("title"));
  M.MapName=Str(O,TEXT("mapName"));
  M.AltText=Str(O,TEXT("altText"));
  M.Credit=Str(O,TEXT("credit"));
  M.Anchor=Str(O,TEXT("id"));
  if (const auto Grid=FindExactField(O,TEXT("grid")))
  {
   JsonObject G;
   const auto P=AppendPointer(At,TEXT("grid"));
   if (!RequireObject(Grid,P,G,S)||!Text(*G,TEXT("type"),P,M.GridType,S)) { return false; }
   if (FindExactField(*G,TEXT("size"))&&!ReadRequiredInteger(*G,TEXT("size"),P,0,1000000,M.GridSize,Token,S)) { return false; }
   M.GridUnits=Str(*G,TEXT("units"));
   G->TryGetNumberField(TEXT("offsetX"),M.GridOffsetX);
   G->TryGetNumberField(TEXT("offsetY"),M.GridOffsetY);
   G->TryGetNumberField(TEXT("distance"),M.GridDistance);
   G->TryGetNumberField(TEXT("scale"),M.GridScale);
  }
  if (const auto Parent=FindExactField(O,TEXT("mapParent")))
  {
   JsonObject ParentObject;
   const auto P=AppendPointer(At,TEXT("mapParent"));
   if (!RequireObject(Parent,P,ParentObject,S)||!Text(*ParentObject,TEXT("id"),P,M.ParentId,S)||
       !ReadOptionalBool(*ParentObject,TEXT("autoScale"),P,M.bAutoScale,S)) { return false; }
   ParentObject->TryGetNumberField(TEXT("offsetX"),M.OffsetX);
   ParentObject->TryGetNumberField(TEXT("offsetY"),M.OffsetY);
   ParentObject->TryGetNumberField(TEXT("scaleX"),M.ScaleX);
   ParentObject->TryGetNumberField(TEXT("scaleY"),M.ScaleY);
  }
  const auto Regions=FindExactField(O,TEXT("mapRegions"));
  if (!Regions) { return true; }
  return Each(Regions,AppendPointer(At,TEXT("mapRegions")),S,[&](const Value& V,const FString& P)
  {
   JsonObject Region;
   auto& A=M.Regions.AddDefaulted_GetRef();
   if (!RequireObject(V,P,Region,S)||!Text(*Region,TEXT("area"),P,A.Area,S)) { return false; }
   if (!Each(FindExactField(*Region,TEXT("points")),AppendPointer(P,TEXT("points")),S,[&](const Value& Point,const FString& Path)
   {
    const Array* Pair=nullptr;
    FVector2D V2;
    if (!RequireArray(Point,Path,Pair,S)||Pair->Num()!=2||(*Pair)[0]->Type!=EJson::Number||(*Pair)[1]->Type!=EJson::Number||
        !(*Pair)[0]->TryGetNumber(V2.X)||!(*Pair)[1]->TryGetNumber(V2.Y)||V2.ContainsNaN())
    { return Invalid(Path,S,TEXT("Expected a finite pair of map coordinates.")); }
    A.Points.Add(V2);
    return true;
   })) { return false; }
   return A.Points.Num()>=3||Invalid(P,S,TEXT("Expected a polygon with at least three points."));
  });
 }

 static void CollectLinks(Chapter& C,int32 Node,const FString& Line)
 {
  int32 At=0;
  while ((At=Line.Find(TEXT("{@"),ESearchCase::CaseSensitive,ESearchDir::FromStart,At))!=INDEX_NONE)
  {
   const int32 Start=At+2;
   At=Start;
   const int32 Space=Line.Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
   if (Space<0||Space-Start>10) { continue; }
   const FString Tag=Line.Mid(Start,Space-Start).ToLower();
   if (Tag!=TEXT("book")&&Tag!=TEXT("adventure")&&Tag!=TEXT("area")) { continue; }
   const int32 End=Line.Find(TEXT("}"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Space);
   if (End==INDEX_NONE||End-Space>4096) { continue; }
   const FString Ref=Line.Mid(Space+1,End-Space-1);
   TArray<FString> Parts;
   Ref.ParseIntoArray(Parts,TEXT("|"),false);
   if (Parts.Num()<2||Parts[1].TrimStartAndEnd().IsEmpty()) { continue; }
   auto& Link=C.Links.AddDefaulted_GetRef();
   Link.Node=Node;
   Link.SourceReference=Ref;
   Link.Label=Parts[0];
   if (Tag==TEXT("area"))
   {
    if (!TryReadAreaDestination(Parts,Link.Label,Link.Area)) { C.Links.Pop(); }
    continue;
   }
   Link.DocumentKind=Tag==TEXT("book")?Dnd5e::Document::Kind::Book:Dnd5e::Document::Kind::Adventure;
   Link.DocumentId=Parts[1].TrimStartAndEnd();
   if (Parts.Num()>2&&!Parts[2].IsEmpty()&&!TryParseBoundedIntegerToken(Parts[2],0,65535,Link.ChapterIndex)) { Link.ChapterIndex=-2; }
   if (Parts.Num()>3) { Link.SectionName=Parts[3]; }
   if (Parts.Num()>4&&!Parts[4].IsEmpty()&&!TryParseBoundedIntegerToken(Parts[4],0,65535,Link.SectionIndex)) { Link.SectionIndex=-2; }
  }
 }

 // Store passage ownership as indices so a long chapter can be displayed by a virtualized list.
 struct FChapterTree
 {
  Chapter& C;
  FReadState& State;
  int32& Count;

  bool Visit(const Value& V,const FString& At,const FString& Field,int32 Parent,int32 Depth)
  {
   if (Depth>64||++Count>2000000) { return Invalid(At,State,TEXT("Volume tree exceeds the supported depth or size.")); }
   if (V->Type==EJson::Null) { return true; }
   if (V->Type==EJson::Array)
   {
    const auto& Items=V->AsArray();
    for (int32 I=0;I<Items.Num();++I)
    {
     if (!Visit(Items[I],AppendPointer(At,FString::FromInt(I)),Field,Parent,Depth)) { return false; }
    }
    return true;
   }
   const int32 Index=C.Nodes.Num();
   auto& N=C.Nodes.AddDefaulted_GetRef();
   N.JsonPointer=At;
   N.Parent=Parent;
   N.Depth=Depth;
   N.Field=Field;
   if (V->Type!=EJson::Object)
   {
    N.Kind=TEXT("text");
    N.Text=Scalar(V);
    CollectLinks(C,Index,N.Text);
    return true;
   }

   const auto& O=*V->AsObject();
   N.Kind=Str(O,TEXT("type"));
   if (N.Kind.IsEmpty()) { N.Kind=Field; }
   N.Title=Str(O,TEXT("name"));
   if (N.Title.IsEmpty()) { N.Title=Str(O,TEXT("caption")); }
   N.Anchor=Str(O,TEXT("id"));
   N.Page=Str(O,TEXT("page"));
   if (N.Kind==TEXT("image"))
   {
    N.ImageIndex=C.Images.Num();
    auto& Pic=C.Images.AddDefaulted_GetRef();
    Pic.Node=Index;
    if (!ReadImage(O,At,Pic,State)) { return false; }
    N.Title=Pic.Title.IsEmpty()?Pic.MapName:Pic.Title;
    N.Text=Pic.AltText;
    CollectLinks(C,Index,N.Title);
    return true;
   }
   if (N.Kind==TEXT("statblock"))
   {
    const FString Source=Str(O,TEXT("source"));
    const FString Tag=Str(O,TEXT("tag"));
    N.Text=(Tag.IsEmpty()?Str(O,TEXT("prop")):Tag)+TEXT("  ")+Source;
   }
   if (N.Kind==TEXT("link"))
   {
    N.Text=Str(O,TEXT("text"));
   }
   if (const auto Roll=FindExactField(O,TEXT("roll"));Roll&&Roll->Type==EJson::Object)
   {
    const auto& Dice=*Roll->AsObject();
    N.Text=Str(Dice,TEXT("exact"));
    if (N.Text.IsEmpty()) { N.Text=Str(Dice,TEXT("min"))+TEXT("-")+Str(Dice,TEXT("max")); }
   }
   CollectLinks(C,Index,N.Title);
   CollectLinks(C,Index,N.Text);
   // All children share the source ordering, including grouped tables, wrappers, read-aloud boxes and galleries.
   for (const auto& Pair:O.Values)
   {
    const FString Key(Pair.Key.Len(),*Pair.Key);
    if (Key==TEXT("type")||Key==TEXT("id")||Key==TEXT("name")||Key==TEXT("caption")||Key==TEXT("page")||
        Key==TEXT("roll")||Key==TEXT("style")||Key==TEXT("colStyles")||Key==TEXT("data")||Key==TEXT("source")||
        Key==TEXT("prop")||Key==TEXT("tag")||Key==TEXT("collapsed")||Key==TEXT("srd")||Key==TEXT("srd52")||
        Key==TEXT("basicRules")||Key==TEXT("basicRules2024")||Key==TEXT("isStriped")||Key==TEXT("isNameGenerator")||
        Key==TEXT("nameDot")||Key==TEXT("skipItalics")||Key==TEXT("skipMarks")||Key==TEXT("alias")) { continue; }
    const auto& Item=Pair.Value;
    const auto Path=AppendPointer(At,Key);
    if (Key==TEXT("rows")&&Item->Type==EJson::Array)
    {
     for (int32 J=0;J<Item->AsArray().Num();++J)
     {
      const auto& Row=Item->AsArray()[J];
      const auto RowPath=AppendPointer(Path,FString::FromInt(J));
      if (Row->Type!=EJson::Array)
      {
       if (!Visit(Row,RowPath,TEXT("row"),Index,Depth+1)) { return false; }
       continue;
      }
      const int32 RowIndex=C.Nodes.Num();
      auto& Line=C.Nodes.AddDefaulted_GetRef();
      Line.Kind=TEXT("row");
      Line.Parent=Index;
      Line.Depth=Depth+1;
      Line.Field=Key;
      Line.JsonPointer=RowPath;
      if (!Visit(Row,RowPath,TEXT("cell"),RowIndex,Depth+2)) { return false; }
     }
    }
    else if (!Visit(Item,Path,Key,Index,Depth+1)) { return false; }
   }
   return true;
  }
 };

 static bool ReadBody(const FDnd5eJsonDocument& Document,Volume& R,TArray<FDnd5eDiagnostic>& Issues,int32& Count)
 {
  FReadState State{Document.Context,Document.JsonText,Issues,R.Identity.SourceId};
  Value Root;
  JsonObject O;
  if (!ValidateReadContext(State)||!ValidateDocumentText(State)||!PreflightJson(State)||!ParseJsonDocument(Root,State)||!RequireObject(Root,TEXT(""),O,State)) { return false; }
  const FString ArrayKey=R.Identity.Category==Dnd5e::Document::Kind::Book?TEXT("bookData"):TEXT("adventureData");
  const Array* Volumes=nullptr;
  if (O->Values.Num()!=1||!ReadRequiredArray(*O,*ArrayKey,TEXT(""),Volumes,State)||Volumes->Num()!=1)
  { return Invalid(TEXT(""),State,TEXT("Expected a single bookData or adventureData row.")); }
  const FString Path=TEXT("/")+ArrayKey+TEXT("/0");
  JsonObject Content;
  if (!RequireObject((*Volumes)[0],Path,Content,State)) { return false; }
  if (Str(*Content,TEXT("id"))!=R.DocumentId||Str(*Content,TEXT("source"))!=R.Identity.SourceId)
  { return Invalid(Path,State,TEXT("The body code and publication must match the index.")); }
  const Array* Parts=nullptr;
  const auto Base=AppendPointer(Path,TEXT("data"));
  if (!ReadRequiredArray(*Content,TEXT("data"),Path,Parts,State)||Parts->Num()!=R.Chapters.Num())
  { return Invalid(Base,State,TEXT("The number of chapter bodies must match the table of contents.")); }
  for (int32 I=0;I<Parts->Num();++I)
  {
   auto& C=R.Chapters[I];
   C.JsonPointer=AppendPointer(Base,FString::FromInt(I));
   const auto& Part=(*Parts)[I];
   JsonObject ChapterObject;
   if (!RequireObject(Part,C.JsonPointer,ChapterObject,State)||!FindExactField(*ChapterObject,TEXT("entries"))||
       FindExactField(*ChapterObject,TEXT("entries"))->Type!=EJson::Array)
   { return Invalid(C.JsonPointer,State,TEXT("Expected a chapter with entries.")); }
   if (!SerializeValue(Part,C.SourceJson,C.JsonPointer,State)) { return false; }
   FChapterTree Walker{C,State,Count};
   if (!Walker.Visit(Part,C.JsonPointer,TEXT("data"),INDEX_NONE,0)) { return false; }
   TMap<FString,int32> Seen;
   for (auto& H:C.Headings)
   {
    int32& Next=Seen.FindOrAdd(H.Text.ToLower());
    H.Node=Dnd5e::Volume::FindHeading(C,H.Text,H.Index>=0?H.Index:Next);
    ++Next;
    if (H.Node==INDEX_NONE) { H.Node=Dnd5e::Volume::FindHeading(C,H.Text); }
    if (H.Node==INDEX_NONE) { H.Node=Dnd5e::Volume::FindHeadingFallback(C,H); }
   }
  }
  auto& Origin=R.Header.Provenance.AddDefaulted_GetRef();
  Origin.SourceId=R.Identity.SourceId;
  Origin.RelativeFilePath=Document.Context.RelativeFilePath;
  Origin.JsonPointer=Path;
  return true;
 }
}

namespace
{
 using namespace Dnd5eJsonReader;
 using FVolumeReadBatch=FDnd5eJsonVolumeReadResult;

 bool ParseVolumeIndex(const TArray<FDnd5eJsonDocument>& Index,FVolumeReadBatch& Result)
 {
  TMap<FDnd5eRecordId,Publications::FSupplement> Unused;
  return Publications::ReadRows(Index,{
   {TEXT("book"),nullptr,Dnd5e::Document::Kind::Book},
   {TEXT("adventure"),nullptr,Dnd5e::Document::Kind::Adventure}},
   TEXT("Dnd5e.Volume.InvalidInput"),Dnd5e::Volume::TryMakeId,Dnd5eJsonReader::Volume::ReadPrimary,Result.Records,Unused,Result.Diagnostics);
 }

 bool ValidateVolumes(FVolumeReadBatch& R)
 {
  FDnd5eVolumeCatalog Validation;
  TArray<FDnd5eDiagnostic> Issues;
  if (!Validation.ReplaceRecords(R.Records,Issues)) { R.Diagnostics.Append(Issues);return false; }
  R.Status=EDnd5eJsonReadStatus::Success;
  return true;
 }

 FVolumeReadBatch ReadVolumes(const TArray<FDnd5eJsonDocument>& Index,TFunctionRef<bool(FDnd5eVolumeRecord&,TArray<FDnd5eDiagnostic>&)> LoadBody)
 {
  FVolumeReadBatch Result;
  Result.Status=EDnd5eJsonReadStatus::Failure;
  if (ParseVolumeIndex(Index,Result))
  {
   for (auto& Record:Result.Records)
   {
    if (!LoadBody(Record,Result.Diagnostics)) { Result.Records.Reset();return Result; }
   }
   if (ValidateVolumes(Result)) { return Result; }
  }
  Result.Records.Reset();
  return Result;
 }
}

FDnd5eJsonVolumeReadResult FDnd5eJsonVolumeReader::ReadDocuments(const TArray<FDnd5eJsonDocument>& Documents)
{
 using namespace Dnd5eJsonLocalDocuments;
 TArray<FDnd5eJsonDocument> Index;
 TMap<FString,const FDnd5eJsonDocument*> Bodies;
 FDnd5eJsonVolumeReadResult Failure;
 Failure.Status=EDnd5eJsonReadStatus::Failure;
 int64 Total=0;
 const auto Key=[](const FString& Scope,const FString& Path){return FString::FromInt(Scope.Len())+TEXT(":")+Scope+Path.ToLower();};
 for (const auto& D:Documents)
 {
  Total+=D.JsonText.Len();
  const auto& Path=D.Context.RelativeFilePath;
  if (Total>134217728||Documents.Num()>1024||Bodies.Contains(Key(D.Context.DatasetNamespace,Path)))
  { LoadError(Failure.Diagnostics,TEXT("Dnd5e.Volume.InvalidDocuments"),TEXT("Too much input or duplicate document path."),Path);return Failure; }
  if (Path.Contains(TEXT("/"))) { Bodies.Add(Key(D.Context.DatasetNamespace,Path),&D); }
  else { Index.Add(D); }
 }
 int32 Count=0;
 auto Result=ReadVolumes(Index,[&](FDnd5eVolumeRecord& R,TArray<FDnd5eDiagnostic>& Issues)
 {
  const auto* D=Bodies.Find(Key(R.Header.RecordId.DatasetNamespace,R.BodyFile));
  if (!D) { return LoadError(Issues,TEXT("Dnd5e.Volume.MissingBody"),TEXT("Missing indexed chapter document."),R.BodyFile); }
  return Dnd5eJsonReader::Volume::ReadBody(**D,R,Issues,Count);
 });
 if (Result.Status==EDnd5eJsonReadStatus::Success&&Bodies.Num()!=Result.Records.Num())
 {
  Result.Status=EDnd5eJsonReadStatus::Failure;
  Result.Records.Reset();
  LoadError(Result.Diagnostics,TEXT("Dnd5e.Volume.UnindexedBody"),TEXT("Found a chapter document without a matching index entry."));
 }
 return Result;
}

FDnd5eJsonVolumeReadResult FDnd5eJsonVolumeReader::ReadDirectory(const FString& DatasetRoot,const FString& DatasetNamespace)
{
 using namespace Dnd5eJsonLocalDocuments;
 FDnd5eJsonVolumeReadResult Failure;
 Failure.Status=EDnd5eJsonReadStatus::Failure;
 FString Root;
 if (!ResolveDatasetRoot(DatasetRoot,DatasetNamespace,Root,Failure.Diagnostics)) { return Failure; }
 int64 Bytes=0;
 auto ReadFile=[&](const FString& Path,FDnd5eJsonDocument& D,TArray<FDnd5eDiagnostic>& Issues)
 {
  FString Full;
  int64 Batch=0;
  if (!ResolveSelectedFile(Root,Path,DatasetNamespace,Full,Issues)||!ReadDocument(Full,Path,DatasetNamespace,Batch,D,Issues)) { return false; }
  Bytes+=Batch;
  if (Bytes>134217728) { return LoadError(Issues,TEXT("Dnd5e.Volume.Limit"),TEXT("Volume dataset exceeds 128 MiB."),Path); }
  return true;
 };
 TArray<FDnd5eJsonDocument> Index;
 for (const TCHAR* Path:{TEXT("books.json"),TEXT("adventures.json")})
 {
  if (!ReadFile(Path,Index.AddDefaulted_GetRef(),Failure.Diagnostics)) { return Failure; }
 }
 int32 Count=0;
 return ReadVolumes(Index,[&](FDnd5eVolumeRecord& R,TArray<FDnd5eDiagnostic>& Issues)
 {
  FDnd5eJsonDocument D;
  return ReadFile(R.BodyFile,D,Issues)&&Dnd5eJsonReader::Volume::ReadBody(D,R,Issues,Count);
 });
}

bool FDnd5eJsonVolumeReader::ReadPassage(const FString& Text,const FString& Namespace,const FString& Source,const FString& File,const FString& Pointer,TArray<FDnd5eInlineContent>& Out)
{
 FDnd5eJsonDocument Document;
 Document.Context.DatasetNamespace=Namespace;
 Document.Context.RelativeFilePath=File;
 TArray<FDnd5eDiagnostic> Issues;
 Dnd5eJsonReader::FReadState S{Document.Context,Text,Issues,Source};
 Out.Reset();
 return Dnd5eJsonReader::ReadInlines(Text,Pointer,Out,S);
}
