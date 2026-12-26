// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h"

namespace Dnd5eVariantRuleFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("variantrules.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("rules-test");D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument Rules()
 {
  return Doc(TEXT(R"json({"variantrule":[
   {"name":"Star chart","source":"SYN","page":6,"ruleType":"VO","type":"section","srd52":true,"basicRules2024":true,
    "additionalSources":[{"source":"OTHER","page":14}],"reprintedAs":["Star chart|REV",{"tag":"hazard","uid":"Storm|REV"}],
    "entries":[{"type":"entries","name":"Travel","entries":["See {@variantrule Star chart|REV|revised charts} and {@variantrule Star chart}."
     ,{"type":"table","caption":"Stars","colLabels":["Star","Score"],"colStyles":["col-6","col-6"],"rows":[["North",2]],"footnotes":["Before dawn."]}]},
     {"type":"inline","entries":["Use the ",{"type":"link","entry":"mapper","href":{"type":"internal","path":"tools.html","hash":"map"}}," now."]},
     {"type":"image","href":{"type":"internal","path":"test/chart.webp"},"title":"Sky map"}]},
   {"name":"Star chart","source":"REV","page":8,"ruleType":"C","type":"entries","entries":["Choose a bearing."]},
   {"name":"New moon","source":"SYN","reprintedAs":["Twilight|ABSENT"],"entries":["No stars."]}]})json"));
 }
 inline FDnd5eJsonDocument Actions()
 {
  return Doc(TEXT(R"json({"action":[{"name":"Chart","source":"SYN","fromVariant":"Star chart|REV","entries":["Look up."]}]})json"),TEXT("actions.json"));
 }
}
