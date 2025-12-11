// File: RecipeIngredientGraph.h - A Bipartite class between ingredients & recipes to manage their relationships,
// to be able to search for recipes by ingredients and vice versa.

#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>
#include "Recipe.h"


class RecipeIngredientGraph
{
private:
    // Adjacency list mapping ingredients to recipes that use them
    // 1st string: ingredient name
    // 2nd vector<string>: list of recipe names that use the ingredient
    std::unordered_map<std::string, std::vector<std::string>> ingredientToRecipes_;

public:
    // Default constructor
    RecipeIngredientGraph() = default;

    // Method to add a recipe and connect it to all its ingredients in the graph
    void AddRecipe(const Recipe &recipe)
    {
        const IngredientNode *current = recipe.ingredientHead; // Start from the head of the ingredient list
        //
        while (current)
        {
            // For each ingredient in the recipe, add an edge: ingredient -> recipe name
            std::vector<std::string> &recipes = ingredientToRecipes_[current->name];

            // Avoid duplicate edges if the same recipe somehow gets added twice for this ingredient (ex. larger serving size)
            bool alreadyListed = false;
            for (const std::string &existingName : recipes)
            {
                // Check if the recipe is already listed for this ingredient
                if (existingName == recipe.name)
                {
                    alreadyListed = true; // if found, set flag to true
                    break;
                }
            }
            
            // If not found, add the recipe name to the list for this ingredient
                if (!alreadyListed)
                {
                    recipes.push_back(recipe.name);
                }

                current = current->next; // move to the next ingredient in the recipe
        }
    }

    // Method to get a list of recipes that use a given ingredient
    // Returns an empty vector if no recipes use the ingredient/ingredient not found
    std::vector<std::string> GetRecipesByIngredient(const std::string &ingredientName) const
    {
        auto it = ingredientToRecipes_.find(ingredientName); // Search for the ingredient in the map
        if (it != ingredientToRecipes_.end())                // If found, return the associated recipe list
        {
            return it->second;
        }
        else
        {
            return {}; // Return empty vector if ingredient not found
        }
    }

    // Method to print the graph for debugging & demo
    void PrintGraph() const
    {
        //If graph is empty, indicate so
        if (ingredientToRecipes_.empty())
        {
            std::cout << "Recipe-ingredient graph is empty.\n";
            return;
        }

        std::cout << "_-_- Recipe-Ingredient Graph -_-_\n";
        // Traverse the adjacency list and print each ingredient with its associated recipes
        for (const auto &pair : ingredientToRecipes_)
        {
            
            const std::string &ingredientName = pair.first; // Store current ingredient name &
            const std::vector<std::string> &recipes = pair.second; // List of recipes using the ingredient
            // Print ingredient name, and then its recipes (if any)
            std::cout << ingredientName << " -> ";
            if (recipes.empty())
            {
                std::cout << "(no recipes)\n";
            }
            else
            {
                for (size_t i = 0; i < recipes.size(); ++i)
                {
                    std::cout << recipes[i];
                    if (i + 1 < recipes.size())
                    {
                        std::cout << ", ";
                    }
                }
                std::cout << "\n";
            }
        }
    }
};
