// Developed by Neko Creative Technologies
#pragma once
#include "Readers/TrapsHazards/Dnd5eJsonTrapHazardLibrary.h"

namespace Dnd5eTrapHazardFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("trapshazards.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("trap-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }

 inline FDnd5eJsonDocument Examples()
 {
  return Doc(TEXT(R"json({"trap":[
   {"name":"Paper Coil","source":"SYN","page":4,"trapHazType":"CMPX","srd":true,
    "rating":[{"tier":2,"threat":"deadly"},{"tier":3,"threat":"nuisance"}],
    "entries":["See {@hazard Paper Coil|SYN} and {@trap Paper Coil}."],"trigger":["A page turns."],
    "initiative":3,"initiativeNote":"See {@trap Paper Coil|ALT}.",
    "eActive":["Fold the page."],"eDynamic":["Roll {@damage 1d4}."],"eConstant":["Ink leaks."],
    "countermeasures":["Cast {@spell Invented Guard|SYN}."],"reprintedAs":["Paper Coil|ALT"]},
   {"name":"Paper Coil","source":"ALT","trapHazType":"TRP","hasFluffImages":true,"duration":[{"type":"special","condition":"Until {@hazard Paper Coil|SYN} ends."}],"entries":["The coil breaks."]},
   {"name":"Paper Ghost","source":"SYN","trapHazType":"HAUNT","hauntBonus":"+0","entries":["A chime sounds."]}],
   "hazard":[{"name":"Paper Coil","source":"SYN","otherSources":[{"source":"OTHER","page":7}],"entries":["Dry paper."]}]
  })json"));
 }

 inline FDnd5eJsonDocument Supplements()
 {
  return Doc(TEXT(R"json({"hazardFluff":[{"name":"Paper Coil","source":"SYN","entries":["Hazard lore."]}],
   "trapFluff":[{"name":"Paper Coil","source":"SYN","entries":["Trap lore."]},{"name":"Unmatched","source":"A","entries":["Unrelated."]}]
  })json"),TEXT("fluff-trapshazards.json"));
 }
}
