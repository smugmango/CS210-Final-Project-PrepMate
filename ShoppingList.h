// File: ShoppingList.h - A ShoppingList class to manage a shopping list based on a selection of recipes,
// combining ingredients and quantities as needed. Uses canonical units internally (oz / fl oz / count)
// so items from multiple recipes can be combined correctly.

#pragma once
#include <string>
#include <iostream>
#include "Ingredient.h"
#include "UnitConverter.h"

// Represents a single logical item on the shopping list.
struct ShoppingItem
{
    std::string name;            // Name of ingredient, e.g. "flour" or "eggs".
    double canonicalAmount;      // Total amount needed in canonical units
    UnitType type;               // MASS, VOLUME, COUNT, or UNKNOWN.
    IngredientCategory category; // Category of the ingredient (Produce, Meat, etc.).

    // Constructor to initialize all fields.
    ShoppingItem(const std::string &itemName,
                 double itemCanonicalAmount,
                 UnitType itemType,
                 IngredientCategory itemCategory)
        : name(itemName),
          canonicalAmount(itemCanonicalAmount),
          type(itemType),
          category(itemCategory) {}
};

// Node type for the singly-linked list used by ShoppingList.
struct ShoppingItemNode
{
    ShoppingItem data;      // The shopping item stored at this node.
    ShoppingItemNode *next; // Pointer to the next node in the list, or nullptr.

    // Constructor to initialize node with a given item.
    explicit ShoppingItemNode(const ShoppingItem &item)
        : data(item), next(nullptr) {}
};

// ---------------- ShoppingList ----------------
// Manages a singly-linked list of ShoppingItemNode objects.
// Supports:
//   - Adding items (and combining duplicates).
//   - Sorting the list using merge sort (by category, then name).
//   - Iterating over the items for display and saving.
class ShoppingList
{
private:
    ShoppingItemNode *head_; // Pointer to the first node in the linked list (or nullptr if empty).

    // MERGE SORT HELPERS:

    // Comparison function for sorting ShoppingItem objects.
    // Defines the ordering used by merge sort.
    // Primary key: IngredientCategory (in the order of the enum).
    // Secondary key: ingredient name (alphabetical).
    // Returns true if 'a' should come *before* 'b' in the sorted order.
    static bool ComesBefore(const ShoppingItem &a, const ShoppingItem &b)
    {
        // First, compare categories using their underlying integer value.
        if (a.category != b.category)
            return static_cast<int>(a.category) < static_cast<int>(b.category);

        // If categories are the same, compare names alphabetically.
        return a.name < b.name;
    }

    // Merge helper for merge sort.
    //   - a: head of the first sorted linked list (may be nullptr).
    //   - b: head of the second sorted linked list (may be nullptr).
    // Returns: Pointer to the head of a new sorted list containing all nodes from a and b.
    // Both lists 'a' and 'b' must already be sorted according to ComesBefore().
    static ShoppingItemNode *Merge(ShoppingItemNode *a, ShoppingItemNode *b)
    {
        // If one of the lists is empty, just return the other one.
        if (!a)
            return b;
        if (!b)
            return a;

        ShoppingItemNode *result = nullptr;

        // Choose the smaller head node (based on ComesBefore) as the new head.
        if (ComesBefore(a->data, b->data))
        {
            result = a;                       // 'a' comes first
            result->next = Merge(a->next, b); // Merge the rest of 'a' with all of 'b'
        }
        else
        {
            result = b;                       // 'b' comes first
            result->next = Merge(a, b->next); // Merge all of 'a' with the rest of 'b'
        }
        return result;
    }

    // Split helper for merge sort.
    // Splits the linked list starting at 'source' into two halves:
    //   - 'front' will point to the first half of the list.
    //   - 'back' will point to the second half.
    // If the list has an odd number of nodes, the extra node goes in the front list.
    // Uses the "slow and fast pointer" strategy:
    //   - 'slow' moves one node at a time.
    //   - 'fast' moves two nodes at a time.
    // When 'fast' reaches the end, 'slow' is roughly at the midpoint.
    static void Split(ShoppingItemNode *source,
                      ShoppingItemNode *&front,
                      ShoppingItemNode *&back)
    {
        // Base case: 0 or 1 node -> no real split needed.
        if (!source || !source->next)
        {
            front = source;
            back = nullptr;
            return;
        }

        ShoppingItemNode *slow = source;       // Will end near the middle.
        ShoppingItemNode *fast = source->next; // Moves twice as fast as 'slow'.

        // Move 'fast' two steps and 'slow' one step until fast reaches the end.
        while (fast)
        {
            fast = fast->next;
            if (fast)
            {
                slow = slow->next;
                fast = fast->next;
            }
        }

        // 'slow' now points to the node before the split point.
        front = source;       // Front list starts at the original head.
        back = slow->next;    // Back list starts after 'slow'.
        slow->next = nullptr; // Terminate the front list.
    }

    // Recursive merge sort on a singly-linked list of ShoppingItemNode.
    //   - head: pointer to the first node of the list to sort (may be nullptr).
    // Returns: Pointer to the head of the sorted list.
    // Algorithm:
    //   1) Base case: if the list has 0 or 1 node, it is already sorted.
    //   2) Recursively split the list into 'front' and 'back' halves.
    //   3) Recursively sort each half.
    //   4) Merge the two sorted halves into a single sorted list.
    static ShoppingItemNode *MergeSort(ShoppingItemNode *head)
    {
        // Base case: empty list or single node -> already sorted.
        if (!head || !head->next)
            return head;

        ShoppingItemNode *front = nullptr;
        ShoppingItemNode *back = nullptr;

        // Split the list into two halves.
        Split(head, front, back);

        // Recursively sort each half.
        front = MergeSort(front);
        back = MergeSort(back);

        // Merge the two sorted halves.
        return Merge(front, back);
    }

public:
    // Constructor: start with an empty list.
    ShoppingList() : head_(nullptr) {}

    // Destructor: free all dynamically allocated nodes.
    ~ShoppingList()
    {
        Clear();
    }

    // Adds an item to the shopping list, or if the item already exists by name,
    // accumulates the canonical amount into the existing node.
    //   - name: ingredient name (key used to detect duplicates).
    //   - canonicalAmount: amount of the ingredient in canonical units  (already converted before calling this method).
    //   - type: UnitType describing what the canonicalAmount represents (MASS / VOLUME / COUNT).
    //   - category: ingredient category (Produce, Meat, etc.).
    void AddOrAccumulateItem(const std::string &name,
                             double canonicalAmount,
                             UnitType type,
                             IngredientCategory category)
    {
        ShoppingItemNode *current = head_;

        // Look for an existing item with the same name.
        while (current)
        {
            if (current->data.name == name)
            {
                // Existing item found.
                // If the unit type differs, warn the user, but still combine the amounts.
                if (current->data.type != type)
                {
                    std::cout << "Warning: Shopping list item \"" << name
                              << "\" has conflicting unit types. Values combined anyway.\n";
                }

                // Combine the canonical amounts so the user sees the total.
                current->data.canonicalAmount += canonicalAmount;
                return; // Done updating this item.
            }
            current = current->next;
        }

        // If we reach here, the item was not found in the list.
        // Create a new ShoppingItem and insert it at the front of the list.
        ShoppingItem newItem(name, canonicalAmount, type, category);
        ShoppingItemNode *newNode = new ShoppingItemNode(newItem);

        newNode->next = head_; // New node points to current head.
        head_ = newNode;       // New node becomes the new head.
    }

    // Public entry point to sort the entire shopping list in-place.
    // Uses a linked-list merge sort (O(n log n)) on the underlying nodes.
    // Sorting order:
    //   1) IngredientCategory (as defined by the enum order).
    //   2) Ingredient name (alphabetical).
    void SortByCategoryAndName()
    {
        head_ = MergeSort(head_);
    }

    // Convenience method to print the list to std::cout (for debugging).
    // Shows the name, amount, and canonical unit for each item.
    void PrintList() const
    {
        if (!head_)
        {
            std::cout << "Shopping list is empty.\n";
            return;
        }

        std::cout << "--- Shopping List ---\n";

        ShoppingItemNode *current = head_;
        while (current)
        {
            const ShoppingItem &item = current->data;

            std::cout << " - " << item.name << ": " << item.canonicalAmount;

            // Choose a label based on the UnitType to give context to canonicalAmount.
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
                std::cout << " (?)";
            }

            std::cout << "\n";
            current = current->next;
        }

        std::cout << "---------------------\n";
    }

    // Accessor that returns the head pointer for read-only traversal.
    // This is used by functions outside the class (e.g., display or save functions).
    // IMPORTANT: Callers should NOT delete or modify the nodes through this pointer.
    ShoppingItemNode *GetHead() const { return head_; }

    // Deletes all nodes in the list and resets head_ to nullptr.
    void Clear()
    {
        ShoppingItemNode *current = head_;
        while (current)
        {
            ShoppingItemNode *tmp = current;
            current = current->next;
            delete tmp; // Free this node.
        }
        head_ = nullptr; // List is now empty.
    }
};