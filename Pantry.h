// File: Pantry.h - A Pantry class to manage ingredients through a hash table (std::unordered_map).
#pragma once

#include <string>
#include <unordered_map>
#include <functional> //for std::function in ForEachItem
#include <iostream>
#include "Ingredient.h"
#include "UnitConverter.h" // for UnitType and ConvertToCanonical

// Represents a single pantry entry for an ingredient
struct PantryItem
{
    double canonicalAmount = 0.0;                            // Amount stored in canonical units (oz, fl oz, or count)
    UnitType type = UnitType::UNKNOWN;                       // MASS, VOLUME, COUNT, or UNKNOWN
    IngredientCategory category = IngredientCategory::OTHER; // Category of the ingredient
};

// Hash-table based Pantry class to store and manage ingredients by name
class Pantry
{
private:
    std::unordered_map<std::string, PantryItem> items_; // Hash table maps ingredient names -> PantryItem

public:
    // Default constructor
    Pantry() = default;

    // Clear all pantry items
    void ClearPantry()
    {
        items_.clear();
    }

    // Add a new ingredient or update existing ingredient in the pantry.
    // The caller passes the amount and unit as entered by the user.
    // Internally, we convert to canonical units so amounts can be combined.
    void AddOrUpdateIngredient(const std::string &ingredientName,
                               double amount,
                               const std::string &unit,
                               IngredientCategory category)
    {
        double canonical = 0.0;
        UnitType type = UnitType::UNKNOWN;

        // Convert to canonical units (oz / fl oz / count)
        if (!ConvertToCanonical(amount, unit, canonical, type))
        {
            std::cout << "Warning: Unit \"" << unit
                      << "\" for ingredient \"" << ingredientName
                      << "\" is not recognized. Ingredient not added to pantry.\n";
            return;
        }

        auto it = items_.find(ingredientName);
        if (it != items_.end())
        {
            // Existing ingredient: combine canonical amounts.
            if (it->second.type != type)
            {
                std::cout << "Note: Ingredient (" << ingredientName
                          << ") already exists with a different unit type: " << static_cast<int>(it->second.type)
                          << " vs " << static_cast<int>(type) << ".\n"
                          << "Amounts will still be combined.\n";
            }
            it->second.canonicalAmount += canonical;
        }
        else
        {
            // New ingredient
            PantryItem newItem;
            newItem.canonicalAmount = canonical;
            newItem.type = type;
            newItem.category = category;
            items_.emplace(ingredientName, newItem);
        }
    }

    // Use a specified canonical amount of an ingredient from the pantry.
    // Caller passes the amount in canonical units (oz / fl oz / count).
    bool UseIngredientCanonical(const std::string &name, double canonicalAmountToUse)
    {
        auto it = items_.find(name);
        if (it != items_.end() && it->second.canonicalAmount >= canonicalAmountToUse)
        {
            it->second.canonicalAmount -= canonicalAmountToUse;
            return true;
        }
        return false;
    }

    // Read-Only: how much of an ingredient is available in canonical units.
    double GetIngredientCanonicalAmount(const std::string &name) const
    {
        auto it = items_.find(name);
        if (it != items_.end())
        {
            return it->second.canonicalAmount;
        }
        return 0.0;
    }

    // Get a pointer to a PantryItem by ingredient name
    PantryItem *FindItem(const std::string &name)
    {
        auto it = items_.find(name);
        if (it != items_.end())
        {
            return &it->second;
        }
        return nullptr;
    }

    // Print all the contents of the pantry (in bucket order, not sorted nor stable)
    void PrintPantryContents() const
    {
        if (items_.empty())
        {
            std::cout << "Pantry is empty.\n";
            return;
        }

        std::cout << "Pantry Contents:\n";
        for (const auto &pair : items_)
        {
            const std::string &name = pair.first;
            const PantryItem &item = pair.second;

            std::cout << "- " << name << ": " << item.canonicalAmount;

            if (item.type == UnitType::MASS)
            {
                std::cout << " oz";
            }
            else if (item.type == UnitType::VOLUME)
            {
                std::cout << " fl oz";
            }
            else if (item.type == UnitType::COUNT)
            {
                std::cout << " (count)";
            }
            else
            {
                std::cout << " (unknown units)";
            }

            std::cout << " (Category: " << static_cast<int>(item.category) << ")\n";
        }
    }

    // Traverse all pantry items and call the provided function on each one.
    // - visit: a callable that takes (const std::string& name, const PantryItem& item)
    // and returns void. The UI layer can decide how to display each row.
    void ForEachItem(const std::function<void(const std::string &, const PantryItem &)> &visit) const
    {
        // Loop through all key-value pairs in the internal hash table.
        for (const auto &pair : items_)
        {
            const std::string &name = pair.first; // ingredient name
            const PantryItem &item = pair.second; // associated data (amount, type, category)
            visit(name, item);                    // call the UI-provided function on this entry
        }
    }
};
