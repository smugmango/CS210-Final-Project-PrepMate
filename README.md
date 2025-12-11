# CS210 Final Project — Recipe Manager

This project is a C++ **Recipe Manager** with a text-based user interface built using **ncurses**.  
It allows the user to add and view recipes, manage a pantry, and support basic unit conversion for ingredient amounts.

---

## Features

- **Recipe Management**
  - Add recipes with names, categories, ingredients, and steps.
  - View recipes in a structured layout using ncurses.
- **Pantry System**
  - Track ingredients the user currently has on hand.
  - Store ingredient amounts in canonical units internally.
- **Unit Conversion**
  - Helper functions to convert units (e.g. tsp, tbsp, cups, etc.) into canonical units for easier storage and comparison.
- **Data Structures (CS210 Focus)**
  - **Binary Search Tree** for recipes (by recipe name).
  - **Linked structures** for ingredients and steps (via `Ingredient.h` and `StepQueue.h`).
  - **Additional ADTs**: pantry, shopping list, and ingredient–recipe relationships (via headers like `Pantry.h`, `RecipeIngredientGraph.h`, `ShoppingList.h`).

> Note: Some logic is implemented inline in header files for this version; only `UnitConverter.cpp` is a separate implementation source file, along with `main.cpp`.

---

## File Overview

- `main.cpp`  
  Entry point of the program. Sets up and runs the ncurses-based UI and coordinates the high-level flows (add recipe, view recipes, pantry, etc.).

- `Ingredient.h`  
  Definitions for ingredient-related structures and logic (such as ingredient nodes, names, amounts, units, and categories).

- `Recipe.h`  
  Recipe representation, including links to ingredients and steps.

- `RecipeBST.h`  
  Binary Search Tree (BST) structure for storing and searching recipes by name.

- `Pantry.h`  
  Structures and functions for storing what ingredients are currently available in the pantry, likely using canonical units.

- `ShoppingList.h`  
  Structures and functions for representing and managing a shopping list of ingredients.

- `StepQueue.h`  
  Queue-like structure to hold ordered steps in a recipe.

- `RecipeIngredientGraph.h`  
  Graph / bipartite relationship between ingredients and recipes (mapping which ingredients are used in which recipes).

- `UnitConverter.h` / `UnitConverter.cpp`  
  Functions and helpers for identifying unit types and converting user-entered units into canonical units (e.g. fluid ounces / ounces / count).

---

## How to Build

### Prerequisites

- **C++ compiler** supporting C++17 (e.g. `g++`)
- **ncurses** installed  
  - On macOS (Homebrew):  
    ```bash
    brew install ncurses
    ```

### Option 1 — Build with `make` (recommended)

From the project directory (where the `Makefile` lives):

```bash
make
