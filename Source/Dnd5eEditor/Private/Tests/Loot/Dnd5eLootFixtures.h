// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Loot/Dnd5eJsonLootLibrary.h"

namespace Dnd5eLootFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("loot.json"),const FString& Scope=TEXT("loot-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({
   "individual":[{"name":"North","source":"SYN","crMin":0,"crMax":4,"table":[
    {"min":1,"max":50,"coins":{"gp":"2d6*10"}},{"min":51,"max":100,"coins":{"sp":"2d4"}}]}],
   "hoard":[{"name":"North","source":"SYN","crMin":0,"crMax":4,"coins":{"pp":"1d6"},
    "table":[{"min":1,"max":100,"gems":{"type":50,"amount":"1d4-1"},"magicItems":[{"type":"A","amount":"1"}]}]}],
   "gems":[{"name":"Green","source":"SYN","type":50,"table":["Synthetic gem"]}],
   "magicItems":[{"name":"Wind","source":"SYN","type":"A","table":[
    {"min":1,"max":40,"item":"{@item Example|SYN}","choose":{"fromItems":["Thing|SYN","Missing"]}},
    {"min":41,"max":100,"item":"Test","table":[{"min":1,"item":"First"},{"min":2,"max":6,"item":"Second"}]}]}]
  })json"));
 }
}
