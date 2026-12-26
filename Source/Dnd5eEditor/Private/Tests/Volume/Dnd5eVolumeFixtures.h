// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Volume/Dnd5eJsonVolumeLibrary.h"

namespace Dnd5eVolumeFixtures
{
 inline FDnd5eJsonDocument Doc(const TCHAR* Path,const TCHAR* Json)
 {
  FDnd5eJsonDocument D;
  D.Context.DatasetNamespace=TEXT("fixture");
  D.Context.RelativeFilePath=Path;
  D.JsonText=Json;
  return D;
 }

 inline TArray<FDnd5eJsonDocument> Documents()
 {
  return {
   Doc(TEXT("books.json"),TEXT(R"json({"book":[{"name":"Field Journal","id":"Note","source":"SYN","group":"supplement",
    "cover":{"type":"internal","path":"covers/a.webp"},"published":"2020-01-01","alias":["Field Notes"],
    "contents":[{"name":"Arrival","headers":["Landing",{"header":"Landing","index":1}]},{"name":"Departure"}]}]})json")),
   Doc(TEXT("adventures.json"),TEXT(R"json({"adventure":[{"name":"Harbor Errand","id":"Note","source":"SYN","group":"supplement",
    "cover":{"type":"internal","path":"covers/b.webp"},"published":"2020-01-02","level":{"start":1,"end":2},
    "contents":[{"name":"Harbor"}]}]})json")),
   Doc(TEXT("book/book-note.json"),TEXT(R"json({"bookData":[{"id":"Note","source":"SYN","data":[
    {"type":"section","id":"a","name":"Arrival","entries":[
      {"type":"entries","id":"here","name":"Landing","entries":["A chart links to {@area the jetty|L2|x}."]},
      {"type":"entries","id":"Here","name":"Landing","entries":["See {@adventure the harbor|Note|0}."]},
      {"type":"image","id":"grid","imageType":"map","title":"Site Plan","width":100,"height":70,
       "href":{"type":"internal","path":"map/site.webp"},"grid":{"type":"square","size":10,"scale":1.5},
       "mapRegions":[{"area":"L2","points":[[2,2],[50,2],[50,40],[2,40]]}]},
      {"type":"gallery","images":[{"type":"image","id":"player","imageType":"mapPlayer","width":100,"height":70,
       "mapParent":{"id":"grid","scaleX":1.2},"href":{"type":"internal","path":"map/player.webp"}}]},
      {"type":"table","caption":"Supplies","colLabels":["Type","Count"],"rows":[["Rope",2]]}
    ]},
    {"type":"section","id":"l2","name":"Departure","page":"ix","entries":["The jetty is quiet."]}
   ]}]})json")),
   Doc(TEXT("adventure/adventure-note.json"),TEXT(R"json({"adventureData":[{"id":"Note","source":"SYN","data":[
    {"type":"section","id":"z","name":"Harbor","entries":["Return to {@book the journal|Note|0|Landing|1}."]}
   ]}]})json"))
  };
 }
}
