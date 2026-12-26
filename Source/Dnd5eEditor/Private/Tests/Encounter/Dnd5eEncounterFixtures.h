// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Encounter/Dnd5eJsonEncounterLibrary.h"

namespace Dnd5eEncounterFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("encounters.json"),const FString& Scope=TEXT("encounter-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({"encounter":[
   {"name":"North","source":"SYN","page":8,"tables":[{"diceExpression":"d100","minlvl":1,"maxlvl":4,
    "rollAttitude":true,"footnotes":["See {@creature Watcher|ABC}."],"table":[
    {"min":1,"max":99,"result":"Bridge {@creature Guard|SYN|lookout}","resultAttitude":"Alert"},
    {"min":0,"max":0,"result":"Mist","resultAttitude":"Calm"}]}]},
   {"name":"South","source":"SYN","tables":[{"diceExpression":"d12 + d8",
    "table":[{"min":2,"max":20,"result":"River crossing"}]}]}]})json"));
 }
}
