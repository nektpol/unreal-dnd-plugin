// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Decks/Dnd5eJsonDeckLibrary.h"

namespace Dnd5eDeckFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("decks.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("deck-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }

 inline FDnd5eJsonDocument Decks()
 {
  return Doc(TEXT(R"json({"deck":[
   {"name":"Paper Stars","source":"SYN","page":4,"srd":true,"basicRules":true,"hasCardArt":true,
    "back":{"type":"image","href":{"type":"internal","path":"mock/shared.webp"}},
    "entries":["Open {@card Sun|Paper Stars|DMG|a bright star}, then {@card Sun|Paper Stars}.","Full list."],
    "cards":[{"uid":"Sun|Paper Stars","count":3},{"uid":"Moon|Other Set|SYN","replacement":true},"Sun|Paper Stars|DMG"],
    "spreads":[{"name":"Two paths","source":"SYN","page":9,"entries":["Choose a path."],
     "seeAlsoBookHeader":["Reading|SYN|0|Paper Stars"],
     "positions":[{"name":"Left","suits":["Fire"],"entries":["Look left."],
      "outcomes":{"adventure":{"ADV":{"sun|paper stars|dmg":"aa1"}}}},{"entries":["Look right."]}],
     "outcomes":{"adventure":{"ADV":{"moon|other set|syn":"bb2"}}}}],
    "reprintedAs":["Small Stars|SYN"],"otherSources":[{"source":"OTHER","page":7}]}]})json"));
 }

 inline FDnd5eJsonDocument Cards()
 {
  return Doc(TEXT(R"json({"card":[
   {"name":"Sun","set":"Paper Stars","source":"DMG","suit":"Fire","value":0,"valueName":"dawn","alias":["Sol"],
    "face":{"type":"image","href":{"type":"internal","path":"mock/sun.webp"}},
    "entries":["{@color Red|#ff0000} {@style Star|dnd-font}. See {@deck Paper Stars|SYN}."]},
   {"name":"Sun","set":"Other Set","source":"DMG","entries":["Unlisted."]},
   {"name":"Moon","set":"Other Set","source":"SYN","face":{"type":"image","href":{"type":"internal","path":"mock/moon.webp"}},
    "back":{"type":"image","href":{"type":"internal","path":"mock/moon-back.webp"}}},
   {"name":"Sun","set":"Paper Stars","source":"ALT","extra":{"n":1}}]})json"),TEXT("cards.json"));
 }

 inline FDnd5eJsonDocument Copy()
 {
  return Doc(TEXT(R"json({"deck":[
   {"name":"Small Stars","source":"SYN","_copy":{"name":"Paper Stars","source":"SYN","_preserve":{"page":true,"srd":true},
    "_mod":{"entries":{"mode":"replaceArr","replace":{"index":1},"items":"Short list."}}}}]})json"),TEXT("copy.json"));
 }
}
