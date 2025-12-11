// File: Recipe.h. A recipe struct that owns an ingredient list and an instruction list.
#pragma once

#include <string>
#include <iostream>
#include "Ingredient.h"
#include "StepQueue.h"

enum class RecipeCategory
{
    Appetizer,
    MainCourse,
    Dessert,
    Beverage,
    Snack
};

struct Recipe
{
    std::string name;               // Name of the recipe
    IngredientNode *ingredientHead; // Head pointer for the ingredient linked list
    StepQueue steps;                // Custom Queue for managing recipe steps

    // Default constructor
    Recipe() : name(""), ingredientHead(nullptr) {}

    // Constructor to initialize recipe with a name
    explicit Recipe(const std::string &recipeName)
        : name(recipeName), ingredientHead(nullptr) {}

    // Destructor to free ingredient list memory
    ~Recipe()
    {
        IngredientNode *current = ingredientHead;
        while (current)
        {
            IngredientNode *temp = current;
            current = current->next;
            delete temp;
        }
    }

    // Copy constructor for deep copying a Recipe
    Recipe(Recipe const &original) : name(original.name),
          ingredientHead(nullptr),
          steps(original.steps) // Utilize StepQueue's copy constructor
    {
        // Deep copy of the ingredient linked list
        IngredientNode *current = original.ingredientHead;
        while (current)
        {
            AppendIngredient(ingredientHead,
                             current->name,
                             current->amount,
                             current->unit,
                             current->category);
            current = current->next;
        }
    }

    // Assignment operator for deep copying a Recipe
    Recipe &operator=(const Recipe &original)
    {
        if (this != &original)
        {
            name = original.name;
            steps = original.steps; // Utilize StepQueue's assignment operator

            // Clear existing ingredient list
            DeleteIngredientList(ingredientHead);
            ingredientHead = nullptr;

            // Deep copy of the ingredient linked list
            const IngredientNode *current = original.ingredientHead;
            while (current)
            {
                AppendIngredient(ingredientHead,
                                 current->name,
                                 current->amount,
                                 current->unit,
                                 current->category);
                current = current->next;
            }
        }
        return *this;
    }
    //Method to add a new ingredient to the recipe
    void AddIngredient(const std::string &name,
                       double amount,
                       const std::string &unit,
                       IngredientCategory category)
    {
        AppendIngredient(ingredientHead, name, amount, unit, category);
    }
    // Add a new step to the recipe
    void AddStep(const std::string & stepDescription) {
        steps.Enqueue(stepDescription);
    }

    //Print the recipe name, ingredients, and steps
    void PrintRecipe() const {
        std::cout << "Recipe: " << name << "\n";
        if(!ingredientHead){
            std::cout << "(no ingredients in recipe) \n";
        } else {
            std::cout << "Ingredients: \n" ;
            PrintIngredients(ingredientHead);
        }

        if(steps.IsEmpty()) {
            std::cout << "(no steps) \n";
        } else {
            StepQueue temp = steps; // Create a copy to preserve original queue
            std::cout << "Steps: \n";
            int stepNumber = 1;
            while(!temp.IsEmpty()) {
                std::cout << stepNumber++ << ". " << temp.Dequeue() << "\n";
            }
        }
    }
};
