// File: RecipeBST.h. A binary search tree to manage recipes by name.
#pragma once
#include <string>
#include <iostream>
#include <functional> // for std::function
#include "Recipe.h"

// Node structure for the Recipe Binary Search Tree
struct RecipeNode
{
    Recipe data;       // Recipe data
    RecipeNode *left;  // Pointer to left child
    RecipeNode *right; // Pointer to right child

    // Constructor to initialize a RecipeNode with a Recipe
    explicit RecipeNode(const Recipe &recipe)
        : data(recipe), left(nullptr), right(nullptr) {}
};

// Recipe Binary Search Tree class that stores recipes by name
class RecipeNameBST
{
private:
    RecipeNode *root_; // Root of the BST

    // Helper Methods
    // Recursive insert by name
    void InsertHelper(RecipeNode *&node, const Recipe &recipe)
    {
        if (!node) // Base case: found the insertion point
        {
            node = new RecipeNode(recipe);
        }
        else if (recipe.name < node->data.name) // if recipe name is less than current node's recipe name
        {
            InsertHelper(node->left, recipe); // then, call InsertHelper on left child
        }
        else // if recipe name is greater than or equal to current node's recipe name
        {
            InsertHelper(node->right, recipe); // then, call InsertHelper on right child
        }
    }
    // Recursive in-order traversal by name
    void PrintByNameHelper(RecipeNode *node) const
    {
        if (node) // Base case: if node is not null
        {
            PrintByNameHelper(node->left); // Traverse left subtree
            std::cout << "Recipe Name: " << node->data.name << "\n";
            node->data.PrintRecipe();
            std::cout << "-------------------------\n";
            PrintByNameHelper(node->right); // Traverse right subtree
        }
    }
    // Recursive search by name
    RecipeNode *SearchByNameHelper(RecipeNode *node, const std::string &recipeName) const
    {
        if (!node || node->data.name == recipeName) // Base case: not found (nullptr) or match (desired RecipeNode)
            return node;
        if (recipeName < node->data.name)                       // If the search name is less than current node's recipe name
            return SearchByNameHelper(node->left, recipeName);  // continue search in left subtree
        else                                                    // If the search name is greater than current node's recipe name
            return SearchByNameHelper(node->right, recipeName); // continue search in right subtree
    }

    // Recursive method to free memory
    void Clear(RecipeNode *node)
    {
        if (node) // Base case: if node is not null
        {
            Clear(node->left);  // Free left subtree
            Clear(node->right); // Free right subtree
            delete node;        // Delete current node
        }
    }
    // Recursive tree traversal helper
    void TraverseInOrderHelper(RecipeNode* node,
                               std::function<void(const Recipe&)> visit) const
    {
        if (!node)
        {
            return; // Base case: empty subtree
        }

        // Traverse left subtree
        TraverseInOrderHelper(node->left, visit);

        // Visit current node's recipe
        visit(node->data);

        // Traverse right subtree
        TraverseInOrderHelper(node->right, visit);
    }

public:
    // Constructor & Destructor
    RecipeNameBST() : root_(nullptr) {}
    ~RecipeNameBST() { Clear(root_); }

    // Method to check if the BST is empty
    bool IsEmpty() const { return root_ == nullptr; }

    // Public method to insert a recipe by name
    void InsertByName(const Recipe &recipe)
    {
        InsertHelper(root_, recipe);
    }

    // Public method to print recipes in order alphabetically by name
    void PrintInOrderByName() const
    {
        // Check if the tree is empty
        if (IsEmpty())
        {
            std::cout << "No recipes available.\n";
            return;
        }
        PrintByNameHelper(root_); // Call the helper function
    }

    // Method to search for a recipe by name
    //  Returns a pointer to the Recipe if found, nullptr otherwise
    // Note: returns pointer to Recipe, not RecipeNode; RecipeNode is internal structure and should not be deleted or modified outside the BST class
    Recipe *SearchByName(const std::string &recipeName) const
    {
        RecipeNode *resultNode = SearchByNameHelper(root_, recipeName); // call helper and store result
        return resultNode ? &resultNode->data : nullptr;                // return a pointer to recipe data if found, or nullptr if resultNode is null
    }

    // Traverse all recipes in alphabetical order (by name),
    // calling the given function on each Recipe.
    void TraverseInOrder(std::function<void(const Recipe&)> visit) const
    {
        TraverseInOrderHelper(root_, visit);
    }
};

/*
class RecipeCategoryBST
{
private:
    RecipeNode *root_; // Root of the BST
    void InsertByCategory(RecipeNode *&node, const Recipe &recipe);
    void InOrderByCategory(RecipeNode *node) const;
    void Clear(RecipeNode *node);
*/
