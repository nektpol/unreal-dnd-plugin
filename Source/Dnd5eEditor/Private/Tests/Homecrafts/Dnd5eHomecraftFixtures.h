// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Homecrafts/Dnd5eJsonHomecraftLibrary.h"

namespace Dnd5eHomecraftFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("homecrafts.json"),const FString& Scope=TEXT("homecraft-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({"crochetPattern":[
   {"name":"Cloud","source":"SYN","designers":["Example maker"],"level":"I","patternType":"wearable",
    "size":[{"name":"Small","width":{"mm":130,"entry":"13 cm"}}],"sizeNote":"Relaxed fit",
    "hooks":[{"name":"Trim","hooks":[3.75,4]}],"yarn":["White wool"],"gauge":["Four rows"],
    "notions":["Buttons"],"instructions":["Start here.",{"type":"entries","name":"Panel","entries":["Join."]}],
    "seeAlsoItem":["Example|SYN"],"seeAlsoCreature":["Mist|SYN"],"hasFluff":true},
   {"name":"Stone","source":"SYN","designers":["Maker"],"level":"B","patternType":"toy",
    "hooks":[5],"yarn":["Gray wool"],"gauge":["Test square"],"instructions":["Fasten off."]}
  ]})json"));
 }
 inline FDnd5eJsonDocument Later()
 {
  return Doc(TEXT(R"json({"crochetPatternFluff":[{"name":"Cloud","source":"SYN","entries":["Sky story. {@sup [{@footnote 1|Extra detail about {@crochet Stone|SYN}.}]}"]}]})json"),TEXT("fluff-homecrafts.json"));
 }
}
