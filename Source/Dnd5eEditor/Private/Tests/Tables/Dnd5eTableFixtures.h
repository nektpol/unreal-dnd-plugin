// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Tables/Dnd5eJsonTableLibrary.h"

namespace Dnd5eTableFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("tables.json"),const FString& Scope=TEXT("table-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({"table":[
   {"name":"North","source":"SYN","page":8,"chapter":{"name":"Winds","index":1,"ordinal":{"type":"chapter","identifier":2}},
    "colLabels":["d6","Weather"],"rows":[[{"type":"cell","roll":{"min":1,"max":3}},"Clear sky {@area East|abc|x} {@font Light|Synthetic} {@comic Clouds}"],
    {"type":"row","style":"row-indent-first","row":["4-6","See {@table South|SYN}. {@item Example||gear|}"]}],"footnotes":["Morning only."],"reprintedAs":["North|NEW"]},
   {"name":"South","source":"SYN","rows":[["Warm air"]]}
  ]})json"));
 }
 inline FDnd5eJsonDocument Later()
 {
  return Doc(TEXT(R"json({"table":[{"name":"North","source":"NEW","rows":[["Later winds"]]}],
   "tableGroup":[{"type":"tableGroup","name":"Directions","source":"SYN","tables":[
   {"type":"table","section":"West","sectionIndex":1,"path":[{"name":"West trail","page":4}],"page":5,"rows":[["Light breeze"]]},
   {"type":"table","caption":"East","rows":[["Rising wind"]]}]}]})json"),TEXT("generated/gendata-tables.json"));
 }
}
