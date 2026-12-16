// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Bastions/Dnd5eJsonFacilityLibrary.h"
#include "Readers/Rewards/Dnd5eJsonRewardLibrary.h"

namespace Dnd5eFacilityFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("bastions.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("bastion-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }

 inline FDnd5eJsonDocument Examples()
 {
  return Doc(TEXT(R"json({"facility":[
   {"name":"Invented Observatory","source":"SYN","page":10,"facilityType":"special","level":5,
    "space":["roomy","vast"],"hirelings":[{"exact":1,"space":"roomy"},{"min":2,"max":4,"space":"vast"}],"orders":["research","empower"],
    "prerequisite":[{"membership":["Cloud Circle"],"spellcastingFocus":["arcane","holy"]},{"proficiency":[{"skill":["history","arcana"]}]}],
    "hasFluff":true,"entries":["Observe the stars. Gain {@reward Invented Star|SYN|a star}. Visit {@facility Invented Observatory|OLD} or {@facility Invented Observatory}."]},
   {"name":"Invented Observatory","source":"OLD","facilityType":"basic","space":["cramped"],"entries":["A quiet retreat."]},
   {"name":"Invented Study","source":"SYN","facilityType":"special","level":9,"space":["roomy"],"hirelings":[{"min":2}],"orders":["craft"],
    "prerequisite":[{"expertise":[{"skill":true}],"spellcastingFocus":true,"otherSummary":{"entry":"Study the sky.","entrySummary":"Study"}}],
    "entries":["A place to learn."]}
  ]})json"));
 }

 inline FDnd5eJsonDocument Extra()
 {
  return Doc(TEXT(R"json({"facilityFluff":[{"name":"Invented Observatory","source":"SYN","entries":["History of the dome."]},
   {"name":"Unmatched","source":"SYN","entries":["A separate account."]}]})json"),TEXT("fluff-bastions.json"));
 }

 inline FDnd5eJsonDocument Gifts()
 {
  return Doc(TEXT(R"json({"reward":[{"name":"Invented Star","source":"SYN","type":"Charm",
   "entries":["A silver gleam."],"seeAlsoFacility":["invented observatory|syn"]}]})json"),TEXT("rewards.json"));
 }
}
