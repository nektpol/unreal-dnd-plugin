// Developed by Neko Creative Technologies
#pragma once
#include "Readers/CultsBoons/Dnd5eJsonCultBoonLibrary.h"

namespace Dnd5eCultBoonFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("cultsboons.json"),const FString& Scope=TEXT("cult-boon-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({
   "cult":[{"name":"Sun Circle","source":"SYN","page":5,"type":"Solar","srd":true,
    "goal":{"entry":"Find the {@i lost} lens."},"cultists":{"entry":"{@creature Bell keeper||Keepers}"},
    "signatureSpells":{"entry":"{@spell Glimmer} (cantrip), {@spell Glow|SYN} (1st level)"},
    "otherSources":[{"source":"OTHER","page":17}],"reprintedAs":["New Circle|NEXT"],
    "entries":[{"type":"entries","name":"Rites","entries":["See {@boon Sun Circle|SYN}."]}]}],
   "boon":[{"name":"Sun Circle","source":"SYN","page":6,"type":"Solar",
    "abilityEntry":"Up to +2 to Wisdom, with an equal penalty to Strength.",
    "signatureSpells":{"entry":"{@spell Ray|SYN} (2nd level)"},
    "reprintedAs":[{"tag":"boon","uid":"New Circle|NEXT"}],"entries":["The {@b light} returns."],"future":{"amount":2}}]
  })json"));
 }
 inline FDnd5eJsonDocument Later()
 {
  return Doc(TEXT(R"json({"cult":[{"name":"New Circle","source":"NEXT","type":"Solar","entries":["Another edition."]}]})json"),TEXT("later.json"));
 }
 inline FDnd5eJsonDocument Exact()
 {
  return Doc(TEXT(R"json({"boon":[{"name":"New Circle","source":"NEXT","type":"Solar","entries":["Exact boon."]}]})json"),TEXT("exact.json"));
 }
}
