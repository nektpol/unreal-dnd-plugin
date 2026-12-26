// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Life/Dnd5eJsonLifeLibrary.h"

namespace Dnd5eLifeFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("names.json"),const FString& Scope=TEXT("life-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({"name":[{"name":"Ridge","source":"SYN","page":8,"tables":[
   {"option":"Valley","diceExpression":"d100","table":[
   {"min":1,"max":38,"result":"Aster"},{"min":39,"max":0,"result":"Zinnia"}]},
   {"option":"Estuary","diceExpression":"d4","table":[{"min":1,"max":4,"result":"Cove"}]}]}]})json"));
 }

 inline FDnd5eJsonDocument History()
 {
  return Doc(TEXT(R"json({
   "lifeClass":[{"name":"Ridge","source":"SYN","reasons":["Travelling","Home"],
    "other":{"Promise/Goal~Plan":["Stay","Go"],"Practice":["Practice daily"]}}],
   "lifeBackground":[{"name":"Ridge","source":"SYN","reasons":["Letters"]}],
   "lifeTrinket":["Wooden compass","A tiny {@creature Watcher|SYN}"]
  })json"),TEXT("life.json"));
 }
}
