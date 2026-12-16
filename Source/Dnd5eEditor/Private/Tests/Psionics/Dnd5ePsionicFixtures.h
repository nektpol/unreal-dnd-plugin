// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Psionics/Dnd5eJsonPsionicLibrary.h"

namespace Dnd5ePsionicFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("psionics.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("psionic-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }

 inline FDnd5eJsonDocument Examples()
 {
  return Doc(TEXT(R"json({"psionic":[
   {"name":"Invented Ripple","type":"D","source":"SYN","page":8,"order":"Echo",
    "entries":["Read {@psionic Invented Ripple|NEXT|the talent} or {@psionic Invented Ripple}."],
    "focus":"Focus on {@skill Perception}.",
    "modes":[
     {"name":"Quiet Bell","cost":{"min":1,"max":4},"concentration":{"duration":2,"unit":"rnd"},
      "entries":["Sense {@condition prone} and roll {@scaledice 1d4|1-4|1d4|psi}."]},
     {"name":"Echoes","entries":["Choose an echo."],"submodes":[
      {"name":"Near Echo","cost":{"min":2,"max":2},"entries":["Watch {@creature Mistling|SYN}."]},
      {"name":"Far Echo","cost":{"min":3,"max":3},"entries":["Listen carefully."]}]}]},
   {"name":"Invented Ripple","source":"NEXT","type":"T","entries":["A small signal."]}
  ]})json"));
 }
}
