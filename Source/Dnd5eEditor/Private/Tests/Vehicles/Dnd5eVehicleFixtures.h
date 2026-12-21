// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Vehicles/Dnd5eJsonVehicleLibrary.h"

namespace Dnd5eVehicleFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("vehicles.json"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("vehicle-test");D.Context.RelativeFilePath=File;D.JsonText=Text;
  return D;
 }

 inline FDnd5eJsonDocument Examples()
 {
  return Doc(TEXT(R"json({"vehicle":[
   {"name":"Paper Kite","source":"SYN","page":4,"vehicleType":"SHIP","srd":true,"terrain":["air","sea"],
    "size":"G","dimensions":["60 ft.","15 ft."],"capCrew":5,"capCrewNote":"including a pilot","capPassenger":1,
    "capCargo":0.5,"cost":5000,"speed":{"fly":{"number":40,"condition":"in wind"},"canHover":true},
    "pace":{"fly":"3\u00bd","swim":2},"str":10,"int":0,"immune":["poison"],"conditionImmune":["prone"],
    "hull":{"ac":13,"hp":42,"dt":5,"acFrom":["paper"]},"actionThresholds":{"2":4,"0":0,"1":1},
    "entries":["See {@vehupgrade Paper Kite|SYN} and {@vehicle Paper Kite}."],
    "control":[{"name":"Handle","entries":["{@atk g} Turn."]}],
    "movement":[{"name":"Rudder","hp":5,"hpNote":"shared","isControl":true,"speed":[{"mode":"air","entries":["Steer."]}]}],
    "weapon":[{"name":"Ink jet","count":2,"size":["L"],"crew":1,"costs":[{"note":"included"},{"cost":25,"note":"ink"}],
     "action":[{"name":"Spray","entries":["Mark {@vehicle Paper Kite|ALT}."]}]}],
    "station":[{"name":"Hatch","entries":["Open."]}],"actionStation":[{"name":"Lift","entries":["Pull."]}],
    "reprintedAs":["Paper Kite|ALT"]},
   {"name":"Paper Kite","source":"ALT","vehicleType":"INFWAR","terrain":["land"],"dex":14,"capCargo":25,
    "speed":50,"pace":4,"hp":{"hp":35,"dt":4,"mt":8},"hasFluffImages":true,"reaction":["Release."]},
   {"name":"Fold","source":"SYN","vehicleType":"CREATURE","terrain":["land"],"type":"vehicle","capCargo":"pilot's gear",
    "ac":[{"ac":12,"from":["cloth"]}],"hp":{"average":5,"formula":"1d8 + 1"}}],
   "vehicleUpgrade":[{"name":"Paper Kite","source":"SYN","otherSources":[{"source":"OTHER","page":7}],
    "upgradeType":["SHP:H","SHP:M"],"entries":["Reinforced paper."]}]
  })json"));
 }

 inline FDnd5eJsonDocument Supplements()
 {
  return Doc(TEXT(R"json({"vehicleFluff":[{"name":"Paper Kite","source":"SYN","entries":["Kite lore."]},
   {"name":"Unmatched","source":"A","entries":["Unrelated."]}]})json"),TEXT("fluff-vehicles.json"));
 }

 inline FDnd5eJsonDocument Maps()
 {
  return Doc(TEXT(R"json({"vehicleFluff":[{"name":"Fold","source":"SYN","images":[
   {"type":"image","imageType":"mapPlayer","mapParent":{"id":"abc"},"href":{"type":"internal","path":"mock/player.webp"},
    "grid":{"type":"square","size":50,"offsetX":-3,"offsetY":0,"scale":2}},
   {"type":"image","imageType":"map","id":"abc","href":{"type":"internal","path":"mock/map.webp"}}]}]})json"),TEXT("maps.json"));
 }
}
