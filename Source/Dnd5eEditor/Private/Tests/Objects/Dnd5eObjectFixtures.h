// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Objects/Dnd5eJsonObjectLibrary.h"

namespace Dnd5eObjectFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("objects.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("object-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }

 inline FDnd5eJsonDocument Examples()
 {
  return Doc(TEXT(R"json({"object":[
   {"name":"Paper Engine","source":"SYN","page":4,"objectType":"SW","size":["T","S"],"isNpc":true,"speed":0,"dex":13,
    "ac":14,"hp":{"special":"Use the {@spell Invented Ward|SYN} total."},"immune":["poison"],"conditionImmune":["blinded"],
    "senses":["short sight"],"entries":["See {@object Paper Engine|ALT} or {@object Paper Engine}."],
    "actionEntries":[{"type":"actions","name":"Flare","entries":[{"type":"attack","attackType":"RW",
      "attackEntries":["{@hit +4} to hit."],"hitEntries":["{@damage 1d4} fire damage."]}]},
     {"type":"entries","name":"Signal","entries":["Use {@action Invented Signal|SYN}."]}],
    "token":{"name":"Shared","source":"SYN"},"tokenCustom":true,"tokenCredit":"Sample artist",
    "altArt":[{"name":"Alternate","source":"SYN"}],"reprintedAs":["Paper Engine|ALT"]},
   {"name":"Paper Engine","source":"ALT","objectType":"GEN","size":["V"],"ac":{"special":"Variable defense."},"hp":20,
    "immune":[{"special":"See {@condition Invented State|ALT}."}],"speed":{"walk":20,"burrow":5}},
   {"name":"Stone Loop","source":"SYN","objectType":"U","size":["L"],"ac":12,"hp":5,"hasToken":true}
  ]})json"));
 }

 inline FDnd5eJsonDocument Supplements()
 {
  return Doc(TEXT(R"json({"objectFluff":[
   {"name":"Paper Engine","source":"SYN","_copy":{"name":"Parent","source":"SYN"}},
   {"name":"Parent","source":"SYN","entries":["An old blueprint."]},
   {"name":"Parent","source":"ALT","entries":["A different publication."]}
  ]})json"),TEXT("fluff-objects.json"));
 }
}
