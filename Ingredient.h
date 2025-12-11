// File: Ingredient.h - Defines the IngredientNode struct and functions to manage a singly-linked list of ingredients.

#pragma once

#include <string>
#include <iostream>

// List of possible ingredient categories
enum class IngredientCategory
{
    PRODUCE,
    MEAT,
    BAKING,
    PANTRY,
    BEVERAGE,
    DAIRY,
    FROZEN,
    OTHER
};

// Singly-linked list node for ingredients
struct IngredientNode
{
    std::string name;            // Name of the ingredient
    double amount;               // Amount of the ingredient needed
    std::string unit;            // Unit of measurement for the amount
    IngredientCategory category; // Category of the ingredient
    IngredientNode *next;        // Pointer to the next ingredient in the list

    IngredientNode(const std::string &inputtedName,
                   double inputtedAmount,
                   const std::string &inputtedUnit,
                   IngredientCategory inputtedCategory)
        : name(inputtedName), amount(inputtedAmount), unit(inputtedUnit), category(inputtedCategory), next(nullptr) {}
};

// Function to add a new ingredient node at the end of the list
inline void AppendIngredient(IngredientNode *&head, const std::string &name, double amount, const std::string &unit, IngredientCategory category)
{
    IngredientNode *newNode = new IngredientNode(name, amount, unit, category); // Create a new ingredient node
    // check if the list is empty
    if (!head)
    {
        head = newNode; // If empty, set head to the new node
    }
    else
    {
        IngredientNode *current = head; // If not empty, Traverse to the end of the list
        while (current->next)
        {
            current = current->next;
        }
        current->next = newNode; // Link the new node at the end of the list
    }
}

// Function to print the ingredient list
inline void PrintIngredients(const IngredientNode *head)
{
    const IngredientNode *current = head; // Start from the head of the list
    while (current)
    {
        std::cout << "   - " << current->amount << " " << current->unit << " of " << current->name << "\n"; // Print ingredient details
        current = current->next;                                                                            // Move to the next node
    }
}

// Function to free the memory allocated for the ingredient list
inline void DeleteIngredientList(IngredientNode *head)
{
    while (head)
    {
        IngredientNode *temp = head; // Temporary pointer to hold the current node
        head = head->next;           // Move head to the next node
        delete temp;                 // Delete the current node
    }
}
