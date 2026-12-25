// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Deities/Dnd5eJsonDeityLibrary.h"

namespace Dnd5eDeityFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("deities.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("deity-test");D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }

 inline FDnd5eJsonDocument Primary()
 {
  return Doc(TEXT(R"json({"deity":[
   {"name":"Miri","pantheon":"Sun","source":"SYN","title":"The Lantern","category":"First lights","page":6,"srd":true,
    "alignment":["N","G"],"domains":["Light","Life"],"piety":true,"plane":"Hilltop","worshipers":"Guides","province":"Dawn",
    "altNames":["Daybreak"],"reprintAlias":"First Ray","additionalSources":[{"source":"EXT","page":15}],
    "symbol":"A {@i bronze} lantern","symbolImg":{"type":"image","href":{"type":"internal","path":"mock/sun.webp"}},
    "entries":[{"type":"section","entries":["Seek {@deity Miri|Moon|SYN|the other}. See {@reward Gilded Star|SYN}.",
     {"type":"image","href":{"type":"internal","path":"mock/lore.webp"}}]}]},
   {"name":"Miri","pantheon":"Moon","source":"SYN","alignment":["N"],"extra":{"note":"unknown"}},
   {"name":"First Ray","pantheon":"Stars","source":"LATE","alignment":["L","N"]}]})json"));
 }

 inline FDnd5eJsonDocument Copies()
 {
  return Doc(TEXT(R"json({"deity":[
   {"name":"Second Light","pantheon":"Sun","source":"END","_copy":{"name":"Miri","pantheon":"Sun","source":"EXT"}},
   {"name":"Miri","pantheon":"Sun","source":"EXT","page":9,"title":"The Guide","piety":false,
    "_copy":{"name":"Miri","pantheon":"Sun","source":"SYN"},"customExtensionOf":"Miri|Sun|SYN","entries":["New account."]}]})json"),TEXT("extended.json"));
 }
}
