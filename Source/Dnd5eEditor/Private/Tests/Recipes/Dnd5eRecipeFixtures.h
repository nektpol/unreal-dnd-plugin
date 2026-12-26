// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Recipes/Dnd5eJsonRecipeLibrary.h"

namespace Dnd5eRecipeFixtures
{
 inline FDnd5eJsonDocument Doc(const FString& Text,const FString& File=TEXT("recipes.json"),const FString& Scope=TEXT("recipe-test"))
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=Scope;D.Context.RelativeFilePath=File;D.JsonText=Text;return D;
 }
 inline FDnd5eJsonDocument First()
 {
  return Doc(TEXT(R"json({"recipe":[
   {"name":"Moss cakes","source":"SYN","page":6,"alias":["Green cakes"],"type":"Snack","dishTypes":["Bread"],
    "diet":"V","allergenGroups":["grain"],"miscTags":["feast"],"makes":6,"serves":{"min":2,"max":4,"note":"with tea"},
    "ingredients":["Salt",{"type":"entries","name":"Batter","page":7,"entries":[
     {"type":"ingredient","entry":"{=amount1/v} cups of meal and {=amount2/c} {@unit {=amount2/c}|pear|pears}","amount1":1.5,"amount2":1.25},
     {"type":"ingredient","entry":"{=amount1/xt} cup of oil","amount1":0.5}]},"See {@recipe Red drizzle|SYN}."],
    "equipment":[{"type":"ingredient","entry":"{=amount1/xt} {@unit {=amount1}|pan|pans}","amount1":1}],
    "instructions":["Fold gently.",{"type":"entries","name":"Finish","entries":["Bake."]}],
    "noteCook":["Serve {@i warm}."],"hasFluff":true},
   {"name":"Red drizzle","source":"SYN","diet":"C","serves":{"exact":1},"ingredients":["Water"],
    "instructions":["Mix."],"hasFluff":true}
  ]})json"));
 }
 inline FDnd5eJsonDocument Later()
 {
  return Doc(TEXT(R"json({"recipeFluff":[
   {"name":"MOSS CAKES","source":"SYN","_copy":{"name":"Red drizzle","source":"SYN"}},
   {"name":"Red drizzle","source":"SYN","entries":["Festival fare. Try {@coinflip flipping one}."]}
  ]})json"),TEXT("fluff-recipes.json"));
 }
}
