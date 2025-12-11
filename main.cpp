// File: main.cpp - Main entry point for the Recipe Manager application.
// Uses ncurses for a text-based UI to manage recipes.
// Phase 1: Focus on recipes (add + view) with ncurses.

#include "Ingredient.h"
#include "Recipe.h"
#include "RecipeBST.h"
#include "Pantry.h"
#include "ShoppingList.h"
#include "RecipeIngredientGraph.h"
#include "UnitConverter.h"

#include <iostream>  // std::cout, std::cin (for hybrid view function)
#include <string>    // std::string
#include <ncurses.h> // ncurses UI functions
#include <sstream>   // std::istringstream for word wrapping
#include <limits>    // std::numeric_limits
#include <cstdlib>   // std::strtod for string -> double conversion
#include <vector>    //std::vector for holding recipe pointers & lines
#include <fstream>   //for saving shopping list to a file

using namespace std; // Simplify standard library usage in this file

// GLOBAL CONSTANTS:

// Maximum number of characters allowed for a single text input in ncurses.
// This is per field, e.g., one ingredient name or one step description.
// ~1 KB is plenty for typical recipe text.
const int MAX_INPUT_LEN = 1023;

// FUNCTION DECLARATIONS:

// Draws a box/frame around the main ncurses window.
void DrawFrame();

// Prompts the user for a string input using ncurses.
//  - row: row where the prompt text will appear; input is on the next line.
//  - prompt: message shown to the user.
// Returns the text the user typed.
string PromptString(int row, const string &prompt);

// Prompts the user for a double value using ncurses.
// Repeats until the user enters a valid numerical value.
//  - row: row where the prompt text will appear.
//  - prompt: message shown to the user.
// Returns the parsed double.
double PromptDouble(int row, const string &prompt);

// Displays a small ncurses menu to let the user select an IngredientCategory.
//  - startRow: the top row where the menu entries begin.
// Returns the chosen IngredientCategory.
IngredientCategory PromptIngredientCategoryNcurses(int startRow);

// Helper to convert IngredientCategory enum to a readable string label.
const char *CategoryToString(IngredientCategory category);

// Helper to convert UnitType to a short unit label for display (e.g., "oz", "fl oz").
const char *UnitTypeToString(UnitType type);

// Flow for planning meals: let user select recipes, generate shopping list, show + save it.
void PlanMealsFlowNcurses(const RecipeNameBST &recipeTree,
                          Pantry &pantry,
                          ShoppingList &shoppingList);

// Displays the shopping list grouped by ingredient category using ncurses.
void DisplayShoppingListGroupedNcurses(const ShoppingList &shoppingList);

// Saves the shopping list grouped by category to a text file on disk.
bool SaveShoppingListToFile(const ShoppingList &shoppingList,
                            const string &filename);

// Prints a potentially long line of text with word wrapping, so it does not
// run past the right edge of the screen.
//  - row: (in/out) current row to start printing on; updated to the last row used.
//  - col: column to start printing each wrapped line.
//  - text: the full string to display.
void PrintWrapped(int &row, int col, const string &text);

// Builds a vector of lines representing a recipe (name, ingredients, steps)
// wrapped to a given maximum width on the right side of the screen.
void BuildRecipeDisplayLines(const Recipe &recipe,
                             int maxWidth,
                             vector<string> &outLines);

// Helper: wraps a single string to fit within maxWidth characters and returns
// the wrapped lines.
vector<string> WrapTextToWidth(const string &text, int maxWidth);

// Some preinstalled recipes for testing and demo
void LoadSampleRecipes(RecipeNameBST &recipeTree);

// Draws the main menu in ncurses and returns the key the user pressed
// (e.g., '1', '2', '0').
int ShowMainMenu();

// Flow to add a new recipe (name, ingredients, steps) using ncurses UI.
// Inserts the completed recipe into the RecipeNameBST.
void AddRecipeFlowNcurses(RecipeNameBST &recipeTree, RecipeIngredientGraph &recipeGraph);

// Flow to view all recipes stored in the BST.
// For now, this temporarily exits ncurses to reuse your existing print logic.
void ViewAllRecipesFlowNcurses(const RecipeNameBST &recipeTree);

// Flow to add a pantry item using ncurses UI.
void AddPantryItemFlowNcurses(Pantry &pantry);

// Flow to view pantry contents in a table-style layout using ncurses.
void ViewPantryFlowNcurses(const Pantry &pantry);

// Flow to give a list of recipes that use an ingredient selected by user with ncurses
void SearchRecipesByIngredientFlowNcurses(const RecipeIngredientGraph &graph);

// MAIN METHOD:

int main()
{
    // Initialize ncurses mode (takes control of the terminal screen).
    initscr();                            // Start ncurses mode.
    cbreak();                             // Disable line buffering; input is processed immediately.
    noecho();                             // Do not echo typed characters automatically.
    keypad(stdscr, TRUE);                 // Enable reading of special keys (arrows, F-keys, etc.).
    mousemask(ALL_MOUSE_EVENTS, nullptr); // Enable mouse / scroll wheel events (if terminal supports them)

    RecipeNameBST recipeTree;          // Binary search tree to store recipes by name.
    Pantry pantry;                     // Pantry to track what ingredients the user already has (canonical units).
    ShoppingList shoppingList;         // Shopping list that will be generated from planned recipes.
    RecipeIngredientGraph recipeGraph; // Graph to map ingredients -> recipes

    // Pre-load some recipes for demo
    LoadSampleRecipes(recipeTree); // input them into the BST
    // The use the BST to load them into the graph too
    recipeTree.TraverseInOrder([&](const Recipe &r)
                               { recipeGraph.AddRecipe(r); });

    bool running = true; // Controls the main application loop.

    while (running)
    {
        // Show the main menu and get the user's choice as a single character.
        int choice = ShowMainMenu();

        switch (choice)
        {
        case '1':
            // User chose: Add Recipe.
            AddRecipeFlowNcurses(recipeTree, recipeGraph);
            break;
        case '2':
            // User chose: View All Recipes.
            ViewAllRecipesFlowNcurses(recipeTree);
            break;
        case '3':
            // User chose: Plan Meals (Generate Shopping List)
            PlanMealsFlowNcurses(recipeTree, pantry, shoppingList);
            break;
        case '4':
            // User chose: View Pantry
            ViewPantryFlowNcurses(pantry);
            break;
        case '5':
            // User chose: Add Pantry Item
            AddPantryItemFlowNcurses(pantry);
            break;
        case '6':
            // User chose: Search recipes by ingredient
            SearchRecipesByIngredientFlowNcurses(recipeGraph);
            break;
        case '0':
            // User chose: Exit.
            running = false;
            break;
        default:
            // Handle invalid or unrecognized options.
            DrawFrame();
            mvprintw(3, 4, "Unknown option. Press any key to try again.");
            refresh(); // Make sure the message is displayed.
            getch();   // Wait for a key press before returning to the menu.
            break;
        }
    }

    // End ncurses mode and restore the terminal to normal behavior.
    endwin();
    return 0;
}

// FUNCTION DEFINITIONS:

// Clears the screen and draws a border around the main ncurses window.
void DrawFrame()
{
    clear();           // Clear all content from the window.
    box(stdscr, 0, 0); // Draw a box using default vertical/horizontal characters.
    // Note: We do NOT call refresh() here. The caller should call refresh()
    // after drawing all content they need.
}

// Prompts the user for a string at a given row using ncurses.
string PromptString(int row, const string &prompt)
{
    // Buffer to hold the input; +1 for the null terminator.
    char buffer[MAX_INPUT_LEN + 1];

    // Print the prompt text on the specified row, starting at column 2.
    mvprintw(row, 2, "%s", prompt.c_str());
    clrtoeol(); // Clear from the cursor to the end of the line for neatness.

    // Turn on echo so that typed characters are visible to the user.
    echo();

    // Move the cursor to the next line (row + 1), column 4, for user input.
    move(row + 1, 4);
    clrtoeol(); // Clear that line to avoid leftover characters.

    // Read at most MAX_INPUT_LEN characters from the user into buffer.
    getnstr(buffer, MAX_INPUT_LEN);

    // Turn echo back off for the rest of the UI.
    noecho();

    // Convert the C-style string buffer into a std::string and return it.
    return string(buffer);
}

// Prompts the user for a double value, re-prompting until valid numeric input is provided.
double PromptDouble(int row, const string &prompt)
{
    while (true)
    {
        // Ask the user for input as a string first.
        string s = PromptString(row, prompt);

        // Use strtod to attempt converting the string to a double.
        char *end = nullptr;
        double value = strtod(s.c_str(), &end);

        // Valid if 'end' is not at the start and we've consumed the entire string.
        if (end != s.c_str() && *end == '\0')
        {
            return value; // Successful parse.
        }

        // If we reach here, parsing failed. Show an error message.
        mvprintw(row + 3, 4, "Invalid number. Press any key to try again...");
        refresh();   // Display the error.
        getch();     // Wait for a key.
        DrawFrame(); // Clear and redraw frame before re-prompting.
    }
}

// Displays an ingredient category selection menu and returns the chosen category.
IngredientCategory PromptIngredientCategoryNcurses(int startRow)
{
    DrawFrame(); // Clear screen and draw border.

    // Title for this selection screen.
    mvprintw(1, 3, "Select Ingredient Category");

    // Show the category options starting at the provided row.
    mvprintw(startRow, 4, "1) Produce");
    mvprintw(startRow + 1, 4, "2) Meat");
    mvprintw(startRow + 2, 4, "3) Baking");
    mvprintw(startRow + 3, 4, "4) Pantry (dry goods)");
    mvprintw(startRow + 4, 4, "5) Beverage");
    mvprintw(startRow + 5, 4, "6) Dairy");
    mvprintw(startRow + 6, 4, "7) Frozen");
    mvprintw(startRow + 7, 4, "8) Other");
    mvprintw(startRow + 9, 4, "Enter choice (1-8): ");
    refresh(); // Draw everything to the screen.

    // Read a single key press from the user.
    int ch = getch();

    // Map the key pressed to an IngredientCategory value.
    switch (ch)
    {
    case '1':
        return IngredientCategory::PRODUCE;
    case '2':
        return IngredientCategory::MEAT;
    case '3':
        return IngredientCategory::BAKING;
    case '4':
        return IngredientCategory::PANTRY;
    case '5':
        return IngredientCategory::BEVERAGE;
    case '6':
        return IngredientCategory::DAIRY;
    case '7':
        return IngredientCategory::FROZEN;
    default:
        return IngredientCategory::OTHER;
    }
}

// Wraps a single string into multiple lines so that no line exceeds maxWidth.
// Splits only on spaces (word wrapping). Returns a vector of wrapped lines.
vector<string> WrapTextToWidth(const string &text, int maxWidth)
{
    vector<string> lines; // Will store the final wrapped lines
    if (maxWidth <= 0)
    {
        return lines; // If width is invalid, return empty result
    }

    istringstream iss(text); // Stream to read words one by one
    string word;
    string currentLine; // Current line we are building

    while (iss >> word) // Read next word separated by whitespace
    {
        // If currentLine is empty, start it with this word.
        if (currentLine.empty())
        {
            currentLine = word;
        }
        else
        {
            // Check if we can add " word" to currentLine without exceeding maxWidth.
            if (static_cast<int>(currentLine.size()) + 1 + static_cast<int>(word.size()) <= maxWidth)
            {
                currentLine += " " + word; // Safe to append with a space
            }
            else
            {
                // Current line would be too long; push it and start a new one.
                lines.push_back(currentLine);
                currentLine = word;
            }
        }
    }

    // After loop, if there's a partially built line, add it as well.
    if (!currentLine.empty())
    {
        lines.push_back(currentLine);
    }

    return lines; // Return all wrapped lines
}

// Prints a long string with word wrapping so that the text does not exceed the screen width.
void PrintWrapped(int &row, int col, const string &text)
{
    // Determine how many columns we can use before hitting the right edge
    // of the screen. COLS is a global variable provided by ncurses.
    int maxWidth = COLS - col - 1; // Leave 1 column margin.
    if (maxWidth <= 0)
    {
        // If the screen is too narrow, we cannot safely print; just return.
        return;
    }

    // Use an istringstream to break the text into words separated by whitespace.
    istringstream iss(text);
    string word;

    int currentCol = col; // Tracks the current column within the line.

    // Read text word by word.
    while (iss >> word)
    {
        int wordLen = static_cast<int>(word.size());

        // If adding this word would exceed the available width,
        // move to the next line.
        if (currentCol > col && currentCol + wordLen > col + maxWidth)
        {
            row++;            // Move down one row.
            currentCol = col; // Reset to starting column.
        }

        // Print the word at the current row and column.
        mvprintw(row, currentCol, "%s", word.c_str());

        // Advance the column: length of the word + one space.
        currentCol += wordLen + 1;

        // Safety check: if we somehow go past the line, wrap to a new line.
        if (currentCol > col + maxWidth)
        {
            row++;
            currentCol = col;
        }
    }

    // When we are done, 'row' now refers to the last line used.
}

// Converts an IngredientCategory enum value to a readable label.
const char *CategoryToString(IngredientCategory category)
{
    switch (category)
    {
    case IngredientCategory::PRODUCE:
        return "Produce";
    case IngredientCategory::MEAT:
        return "Meat";
    case IngredientCategory::BAKING:
        return "Baking";
    case IngredientCategory::PANTRY:
        return "Pantry";
    case IngredientCategory::BEVERAGE:
        return "Beverage";
    case IngredientCategory::DAIRY:
        return "Dairy";
    case IngredientCategory::FROZEN:
        return "Frozen";
    case IngredientCategory::OTHER:
        return "Other";
    default:
        return "Unknown";
    }
}

// Converts a UnitType enum value into a small unit label for printing.
const char *UnitTypeToString(UnitType type)
{
    switch (type)
    {
    case UnitType::MASS:
        return "oz"; // stored as ounces
    case UnitType::VOLUME:
        return "fl oz"; // stored as fluid ounces
    case UnitType::COUNT:
        return "(count)"; // stored as count
    default:
        return "(units)";
    }
}

// Builds a list of display lines for a recipe, including:
// "Recipe: name", "Ingredients:", each ingredient, "Steps:", each step.
// All text is wrapped to maxWidth so it fits in the right column.
// NOTE: maxWidth is the total horizontal space available for text from the
// starting column to the inside of the right border.
void BuildRecipeDisplayLines(const Recipe &recipe,
                             int maxWidth,
                             vector<string> &outLines)
{
    outLines.clear(); // Start with an empty list of lines

    if (maxWidth < 10)
    {
        // If width is too small, there is not much we can do; return minimal info.
        outLines.push_back("Recipe: " + recipe.name);
        return;
    }

    // We often indent content lines by 2 spaces ("  "), so this is the width
    // available for the actual text after the indent.
    int contentWidth = maxWidth - 2;

    // --- Recipe name (wrapped to full maxWidth, no extra indent) ---
    {
        string title = "Recipe: " + recipe.name;
        vector<string> nameLines = WrapTextToWidth(title, maxWidth);
        for (const string &line : nameLines)
        {
            outLines.push_back(line);
        }
    }

    outLines.push_back(""); // blank line

    // --- Ingredients section ---
    outLines.push_back("Ingredients:");
    const IngredientNode *ing = recipe.ingredientHead;

    if (!ing)
    {
        // No ingredients present
        outLines.push_back("  (none)");
    }
    else
    {
        while (ing)
        {
            // Build a single logical line for this ingredient:
            // "- 2 cup flour", etc.
            ostringstream oss;
            oss << "- " << ing->amount << " " << ing->unit << " " << ing->name;
            string ingredientLine = oss.str();

            // Wrap this ingredient text to fit into contentWidth (excluding indent).
            vector<string> wrapped = WrapTextToWidth(ingredientLine, contentWidth);

            // Add each wrapped line with a 2-space indent so it looks nested.
            for (const string &wLine : wrapped)
            {
                outLines.push_back("  " + wLine);
            }

            ing = ing->next; // Move to the next ingredient in the linked list
        }
    }

    outLines.push_back(""); // blank line between sections

    // --- Steps section ---
    outLines.push_back("Steps:");
    StepNode *step = recipe.steps.GetHead();

    if (!step)
    {
        outLines.push_back("  (none)");
    }
    else
    {
        int stepNumber = 1;
        while (step)
        {
            // Build text like "1. Chop the onions..."
            string stepText = to_string(stepNumber) + ". " + step->description;

            // Wrap this step text to contentWidth (indent accounted for).
            vector<string> wrapped = WrapTextToWidth(stepText, contentWidth);

            // Again, indent so it looks nice under "Steps:"
            for (const string &wLine : wrapped)
            {
                outLines.push_back("  " + wLine);
            }

            step = step->next;
            ++stepNumber;
        }
    }
}

// Adds a few hard-coded sample recipes to the BST for testing/demo.
//  - recipeTree: tree that stores recipes by name.
void LoadSampleRecipes(RecipeNameBST &recipeTree)
{
    // ----- Sample Recipe 1: Pancakes -----
    Recipe pancakes("Fluffy Pancakes");

    // Ingredients for Pancakes
    pancakes.AddIngredient("All-purpose flour", 1.5, "cups", IngredientCategory::BAKING);
    pancakes.AddIngredient("Baking powder", 3.5, "tsp", IngredientCategory::BAKING);
    pancakes.AddIngredient("Salt", 0.5, "tsp", IngredientCategory::PANTRY);
    pancakes.AddIngredient("Sugar", 1.0, "tbsp", IngredientCategory::BAKING);
    pancakes.AddIngredient("Milk", 1.25, "cups", IngredientCategory::DAIRY);
    pancakes.AddIngredient("Egg", 1.0, "count", IngredientCategory::DAIRY);
    pancakes.AddIngredient("Butter", 3.0, "tbsp", IngredientCategory::DAIRY);

    // Steps for Pancakes
    pancakes.AddStep("In a bowl, whisk together flour, baking powder, salt, and sugar.");
    pancakes.AddStep("Melt butter. Then, in another bowl, whisk together milk, egg, and melted butter.");
    pancakes.AddStep("Pour the wet ingredients into the dry ingredients and stir until just combined.");
    pancakes.AddStep("Heat a lightly oiled griddle or pan over medium heat.");
    pancakes.AddStep("Pour batter onto the griddle and cook until bubbles form, then flip and cook until golden.");

    recipeTree.InsertByName(pancakes);

    // ----- Sample Recipe 2: Grilled Cheese Sandwich -----
    Recipe grilledCheese("Grilled Cheese Sandwich");

    grilledCheese.AddIngredient("Bread slices", 2.0, "count", IngredientCategory::PANTRY);
    grilledCheese.AddIngredient("Cheddar cheese slices", 2.0, "count", IngredientCategory::DAIRY);
    grilledCheese.AddIngredient("Butter", 1.0, "tbsp", IngredientCategory::DAIRY);

    grilledCheese.AddStep("Butter one side of each bread slice.");
    grilledCheese.AddStep("Place one slice, butter side down, in a skillet over medium heat.");
    grilledCheese.AddStep("Add cheese slices on top, then the second slice of bread, butter side up.");
    grilledCheese.AddStep("Cook until the bottom is golden brown, then flip and cook until cheese is melted.");

    recipeTree.InsertByName(grilledCheese);

    // ----- Sample Recipe 3: Simple Salad -----
    Recipe salad("Simple Garden Salad");

    salad.AddIngredient("Lettuce", 2.0, "cups", IngredientCategory::PRODUCE);
    salad.AddIngredient("Cherry tomatoes", 8.0, "count", IngredientCategory::PRODUCE);
    salad.AddIngredient("Cucumber", 0.5, "count", IngredientCategory::PRODUCE);
    salad.AddIngredient("Olive oil", 2.0, "tbsp", IngredientCategory::PANTRY);
    salad.AddIngredient("Lemon juice", 1.0, "tbsp", IngredientCategory::PRODUCE);
    salad.AddIngredient("Salt", 0.25, "tsp", IngredientCategory::PANTRY);
    salad.AddIngredient("Black pepper", 0.25, "tsp", IngredientCategory::PANTRY);

    salad.AddStep("Chop the lettuce and place it in a large bowl.");
    salad.AddStep("Halve the cherry tomatoes and slice the cucumber; add to the bowl.");
    salad.AddStep("In a small bowl, whisk together olive oil, lemon juice, salt, and pepper.");
    salad.AddStep("Pour the dressing over the vegetables and toss to combine.");

    recipeTree.InsertByName(salad);

    // ----- Sample Recipe 4: Pumpkin-Oatmeal Bites -----
    Recipe pumpkinOatmealBites("Pumpkin-Oatmeal Bites");

    // Ingredients
    pumpkinOatmealBites.AddIngredient("All-purpose flour", 2.0, "cups", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Ground cinnamon", 1.0, "tsp", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Baking soda", 0.5, "tsp", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Baking powder", 0.5, "tsp", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Salt", 0.5, "tsp", IngredientCategory::PANTRY);
    pumpkinOatmealBites.AddIngredient("Ground nutmeg", 0.5, "tsp", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Butter", 1.0, "cup", IngredientCategory::DAIRY);
    pumpkinOatmealBites.AddIngredient("Packed light brown sugar", 1.5, "cups", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Eggs", 2.0, "count", IngredientCategory::DAIRY);
    pumpkinOatmealBites.AddIngredient("Canned pumpkin", 0.75, "cup", IngredientCategory::PANTRY);
    pumpkinOatmealBites.AddIngredient("Quick-cooking rolled oats", 3.0, "cups", IngredientCategory::BAKING);
    pumpkinOatmealBites.AddIngredient("Semisweet chocolate chips", 1.0, "cup", IngredientCategory::BAKING);

    // Steps
    pumpkinOatmealBites.AddStep("Stir together flour, cinnamon, baking soda, baking powder, salt, and nutmeg. Set aside.");
    pumpkinOatmealBites.AddStep("In a large mixer bowl, beat butter or margarine until softened.");
    pumpkinOatmealBites.AddStep("Add brown sugar and beat until fluffy.");
    pumpkinOatmealBites.AddStep("Add eggs and continue to beat.");
    pumpkinOatmealBites.AddStep("Beat in canned pumpkin.");
    pumpkinOatmealBites.AddStep("Add the flour mixture and beat until well mixed.");
    pumpkinOatmealBites.AddStep("Stir in oats and chocolate chips (avoid using a hand mixer here so chips do not break).");
    pumpkinOatmealBites.AddStep("Drop dough by spoonfuls onto an ungreased cookie sheet (about silver-dollar sized).");
    pumpkinOatmealBites.AddStep("Bake at 350 degrees for about 12 minutes or until done, then remove and cool.");

    recipeTree.InsertByName(pumpkinOatmealBites);

    // ----- Sample Recipe 5: Gigi Mac -----
    Recipe gigiMac("Gigi Mac");

    // Ingredients
    gigiMac.AddIngredient("Rigatoni or penne pasta", 16.0, "oz", IngredientCategory::PANTRY);
    gigiMac.AddIngredient("Extra virgin olive oil", 0.5, "cup", IngredientCategory::PANTRY);
    gigiMac.AddIngredient("Fresh garlic (minced)", 1.0, "tbsp", IngredientCategory::PRODUCE);
    gigiMac.AddIngredient("Shallot (minced)", 1.0, "count", IngredientCategory::PRODUCE);
    gigiMac.AddIngredient("Tomato paste", 0.67, "cup", IngredientCategory::PANTRY);
    gigiMac.AddIngredient("Heavy cream", 1.33, "cup", IngredientCategory::DAIRY);
    gigiMac.AddIngredient("Salt", 1.0, "tsp", IngredientCategory::PANTRY);         // 'to taste' but needs some numeric placeholder
    gigiMac.AddIngredient("Black pepper", 0.5, "tsp", IngredientCategory::PANTRY); // same reasoning
    gigiMac.AddIngredient("Freshly grated parmesan", 0.5, "cup", IngredientCategory::DAIRY);
    gigiMac.AddIngredient("Unsalted butter", 2.0, "tbsp", IngredientCategory::DAIRY);
    gigiMac.AddIngredient("Pasta water", 1.0, "cup", IngredientCategory::PANTRY); // reserved pasta water
    gigiMac.AddIngredient("Fresh basil (optional garnish)", 1.0, "tbsp", IngredientCategory::PRODUCE);
    gigiMac.AddIngredient("Red pepper flakes (optional)", 1.0, "tsp", IngredientCategory::PANTRY);

    // Steps
    gigiMac.AddStep("Bring a large pot of salted water to a boil. Add pasta and cook according to package instructions. Reserve at least 1 cup of pasta water, then drain.");
    gigiMac.AddStep("In a saucepan over medium heat, warm the olive oil. Add garlic, shallot, and tomato paste and cook 4–5 minutes until the paste darkens from bright red to reddish brown.");
    gigiMac.AddStep("Add heavy cream and stir until incorporated. Simmer for 2–3 minutes.");
    gigiMac.AddStep("Season with salt and black pepper. Stir to combine.");
    gigiMac.AddStep("Add grated parmesan, butter, and 1/2 cup of pasta water. Stir until the sauce becomes smooth and creamy. Add more pasta water if a thinner consistency is desired.");
    gigiMac.AddStep("Add cooked pasta to the sauce and toss to coat evenly. Optionally top with fresh basil, grated parmesan, parsley, or red pepper flakes.");

    recipeTree.InsertByName(gigiMac);

    // ----- Sample Recipe 6: Chorizo & Black Bean Quesadillas -----
    Recipe quesadillas("Chorizo & Black Bean Quesadillas");

    // Ingredients
    quesadillas.AddIngredient("Flour tortillas", 4.0, "count", IngredientCategory::PANTRY);
    quesadillas.AddIngredient("Mexican chorizo", 8.0, "oz", IngredientCategory::MEAT);
    quesadillas.AddIngredient("Black beans", 1.0, "cup", IngredientCategory::PANTRY);
    quesadillas.AddIngredient("Shredded cheese", 1.5, "cups", IngredientCategory::DAIRY);
    quesadillas.AddIngredient("Onion", 0.5, "count", IngredientCategory::PRODUCE);
    quesadillas.AddIngredient("Olive oil", 1.0, "tbsp", IngredientCategory::PANTRY);

    // Steps
    quesadillas.AddStep("Heat a skillet over medium heat and cook the chorizo until browned.");
    quesadillas.AddStep("Add diced onion and cook until softened.");
    quesadillas.AddStep("Stir in black beans and warm through.");
    quesadillas.AddStep("Place a tortilla in a clean skillet and sprinkle cheese over half.");
    quesadillas.AddStep("Spoon the chorizo mixture on top, fold the tortilla, and cook until crisp.");
    quesadillas.AddStep("Flip and cook the other side until golden and cheese is melted.");

    recipeTree.InsertByName(quesadillas);

    // ----- Sample Recipe 7: Ham Sandwiches -----
    Recipe hamSandwich("Ham Sandwiches");

    // Ingredients
    hamSandwich.AddIngredient("Bread slices", 2.0, "count", IngredientCategory::PANTRY);
    hamSandwich.AddIngredient("Sliced ham", 4.0, "oz", IngredientCategory::MEAT);
    hamSandwich.AddIngredient("Cheese slices", 1.0, "count", IngredientCategory::DAIRY);
    hamSandwich.AddIngredient("Mayonnaise", 1.0, "tbsp", IngredientCategory::PANTRY);
    hamSandwich.AddIngredient("Lettuce", 1.0, "leaf", IngredientCategory::PRODUCE);
    hamSandwich.AddIngredient("Tomato", 2.0, "slices", IngredientCategory::PRODUCE);

    // Steps
    hamSandwich.AddStep("Spread mayonnaise on one side of each bread slice.");
    hamSandwich.AddStep("Layer ham and cheese on one slice of bread.");
    hamSandwich.AddStep("Add lettuce and tomato slices on top.");
    hamSandwich.AddStep("Close the sandwich with the second slice of bread.");
    hamSandwich.AddStep("Cut in half and serve.");

    recipeTree.InsertByName(hamSandwich);
}

// Displays the main menu and returns the key pressed (e.g., '1', '2', '0').
int ShowMainMenu()
{
    DrawFrame(); // Clear the screen and draw the border box.

    // Display title and menu options.
    mvprintw(1, 3, "PrepMate: A Personal Recipe & Inventory Manager");
    mvprintw(3, 4, "1) Add Recipe");
    mvprintw(4, 4, "2) View All Recipes");
    mvprintw(5, 4, "3) Plan Meals (Generate Shopping List)");
    mvprintw(6, 4, "4) View Pantry");
    mvprintw(7, 4, "5) Add Items to Pantry");
    mvprintw(8, 4, "6) Search recipes by ingredient");
    mvprintw(10, 4, "0) Exit");

    // Prompt the user for a choice.
    mvprintw(12, 4, "Select an option: ");
    refresh(); // Make sure the menu is visible.

    // Wait for a single key press and return it.
    int ch = getch();
    return ch;
}

// Flow for adding a new recipe using ncurses UI, with a two-column layout:
// Left column: ingredients, Right column: steps, Bottom: prompt.
void AddRecipeFlowNcurses(RecipeNameBST &recipeTree, RecipeIngredientGraph &recipeGraph)
{
    // --- Ask for recipe name ---
    DrawFrame();
    mvprintw(1, 3, "Add New Recipe");
    refresh();

    string recipeName = PromptString(3, "Enter recipe name:");
    if (recipeName.empty())
    {
        // If the user did not enter a name, show a warning and return.
        DrawFrame();
        mvprintw(3, 4, "Recipe name cannot be empty. Press any key to return.");
        refresh();
        getch();
        return;
    }

    // Create a Recipe object with the provided name.
    Recipe recipe(recipeName);

    // Decide column positions.
    int leftCol = 2;         // Left column starting X
    int rightCol = COLS / 2; // Right column starting X (roughly middle)

    // 1) INGREDIENT ENTRY LOOP
    bool addingIngredients = true;
    while (addingIngredients)
    {
        DrawFrame();
        int row = 1;

        // Recipe title centered-ish at the top
        mvprintw(row++, leftCol, "Recipe: %s", recipe.name.c_str());
        row++; // blank line

        // ----- Left Column: Ingredients -----
        int ingRow = row;
        mvprintw(ingRow++, leftCol, "Ingredients:");
        if (!recipe.ingredientHead)
        {
            mvprintw(ingRow++, leftCol + 2, "(none yet)");
        }
        else
        {
            IngredientNode *cur = recipe.ingredientHead;
            while (cur && ingRow < LINES - 4)
            {
                mvprintw(ingRow++, leftCol + 2, "- %.2f %s %s",
                         cur->amount,
                         cur->unit.c_str(),
                         cur->name.c_str());
                cur = cur->next;
            }
        }

        //  Right Column: Steps (if any exist yet)
        int stepRow = row;
        mvprintw(stepRow++, rightCol, "Steps:");
        StepNode *stepCur = recipe.steps.GetHead();
        if (!stepCur)
        {
            mvprintw(stepRow++, rightCol + 2, "(none yet)");
        }
        else
        {
            int stepNumber = 1;
            while (stepCur && stepRow < LINES - 4)
            {
                int printRow = stepRow;
                string stepText = to_string(stepNumber) + ". " + stepCur->description;
                PrintWrapped(printRow, rightCol + 2, stepText);
                stepRow = printRow + 1;
                stepCur = stepCur->next;
                stepNumber++;
            }
        }

        // Bottom prompt
        mvprintw(LINES - 3, leftCol, "Add ingredient? (y/n)");
        refresh();

        int ch = getch();
        if (ch == 'n' || ch == 'N')
        {
            // Stop adding ingredients.
            break;
        }
        if (ch != 'y' && ch != 'Y')
        {
            // Ignore any other key and re-ask.
            continue;
        }

        // Screen for entering ingredient details.
        DrawFrame();
        int inputRow = 1;
        mvprintw(inputRow++, leftCol, "Recipe: %s", recipe.name.c_str());
        mvprintw(inputRow++, leftCol, "Add Ingredient");

        // Ingredient name.
        string ingredientName = PromptString(inputRow, "Ingredient name:");
        inputRow += 3;

        if (ingredientName.empty())
        {
            mvprintw(inputRow, leftCol, "Name cannot be empty. Press any key to skip.");
            refresh();
            getch();
            continue;
        }

        // Ingredient amount.
        double amount = PromptDouble(inputRow, "Amount (decimal value):");
        inputRow += 3;

        // Ingredient unit.
        string unit = PromptString(inputRow, "Unit (e.g., cups, tbsp, pcs):");
        inputRow += 3;

        // Ingredient category (e.g., PRODUCE, MEAT, etc.).
        IngredientCategory category = PromptIngredientCategoryNcurses(inputRow);

        // Add this ingredient to the recipe's ingredient list.
        recipe.AddIngredient(ingredientName, amount, unit, category);
    }

    // 2) STEP ENTRY LOOP
    bool addingSteps = true;
    while (addingSteps)
    {
        DrawFrame();
        int row = 1;

        // Recipe title
        mvprintw(row++, leftCol, "Recipe: %s", recipe.name.c_str());
        row++; // blank line

        // Left Column: Ingredients (final list)
        int ingRow = row;
        mvprintw(ingRow++, leftCol, "Ingredients:");
        if (!recipe.ingredientHead)
        {
            mvprintw(ingRow++, leftCol + 2, "(none)");
        }
        else
        {
            IngredientNode *cur = recipe.ingredientHead;
            while (cur && ingRow < LINES - 4)
            {
                mvprintw(ingRow++, leftCol + 2, "- %.2f %s %s",
                         cur->amount,
                         cur->unit.c_str(),
                         cur->name.c_str());
                cur = cur->next;
            }
        }

        // Right Column: Steps
        int stepRow = row;
        mvprintw(stepRow++, rightCol, "Steps:");
        StepNode *stepCur = recipe.steps.GetHead();
        if (!stepCur)
        {
            mvprintw(stepRow++, rightCol + 2, "(none yet)");
        }
        else
        {
            int stepNumber = 1;
            while (stepCur && stepRow < LINES - 4)
            {
                int printRow = stepRow;
                string stepText = to_string(stepNumber) + ". " + stepCur->description;
                PrintWrapped(printRow, rightCol + 2, stepText);
                stepRow = printRow + 1;
                stepCur = stepCur->next;
                stepNumber++;
            }
        }

        // Bottom prompt
        mvprintw(LINES - 3, leftCol, "Add step? (y/n)");
        refresh();

        int ch = getch();
        if (ch == 'n' || ch == 'N')
        {
            // Stop adding steps.
            break;
        }
        if (ch != 'y' && ch != 'Y')
        {
            // Invalid input; ask again.
            continue;
        }

        // Screen for entering step description.
        DrawFrame();
        int inputRow = 1;
        mvprintw(inputRow++, leftCol, "Recipe: %s", recipe.name.c_str());
        mvprintw(inputRow++, leftCol, "Add Step");

        string stepDescription = PromptString(inputRow, "Enter step description:");

        if (stepDescription.empty())
        {
            mvprintw(inputRow + 2, leftCol, "Step cannot be empty. Press any key to skip.");
            refresh();
            getch();
        }
        else
        {
            // Add the step to the recipe's StepQueue.
            recipe.AddStep(stepDescription);
        }
    }

    // Insert the fully built recipe into the BST (by recipe name).
    recipeTree.InsertByName(recipe);
    // Insert the fully built recipe into the BST (by recipe name).
    recipeGraph.AddRecipe(recipe);

    // Inform the user that the recipe was added successfully.
    DrawFrame();
    mvprintw(3, 4, "Recipe \"%s\" added successfully!", recipeName.c_str());
    mvprintw(5, 4, "Press any key to return to main menu...");
    refresh();
    getch();
}

// Flow to browse all recipes using a two-column ncurses layout with boxes.
// Left column: scrollable list of recipes with highlight on the selected one.
// Right column: details of the selected recipe (ingredients + steps), scrollable.
// Controls:
//   - Up/Down arrows: move selection in the recipe list
//   - W/S keys: scroll the details (right column) up/down
//   - Q: return to main menu
void ViewAllRecipesFlowNcurses(const RecipeNameBST &recipeTree)
{
    DrawFrame(); // Clear screen and draw outer border

    // If there are no recipes, show a simple message and return.
    if (recipeTree.IsEmpty())
    {
        mvprintw(3, 4, "No recipes available.");
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // =====================================
    // 1) Collect all recipes into a vector
    // =====================================
    vector<const Recipe *> recipes;

    recipeTree.TraverseInOrder([&](const Recipe &r)
                               { recipes.push_back(&r); });

    if (recipes.empty())
    {
        mvprintw(3, 4, "No recipes available.");
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // =====================================
    // 2) Selection + scrolling state
    // =====================================
    int selectedIndex = 0;     // Selected recipe in list
    int leftTopIndex = 0;      // Index of top recipe visible in left list
    int rightScrollOffset = 0; // Scroll offset for right column text
    bool done = false;         // Exit flag for this viewer

    // =====================================
    // 3) Main loop for this screen
    // =====================================
    while (!done)
    {
        DrawFrame(); // redraw outer frame each loop

        // Layout constants
        int outerTop = 1;            // first row inside outer border
        int outerBottom = LINES - 2; // last row inside outer border
        int outerLeft = 1;           // first col inside outer border
        int outerRight = COLS - 2;   // last col inside outer border

        int midX = (outerLeft + outerRight) / 2; // horizontal split between columns

        int titleRow = outerTop;           // row for title
        int infoRow = outerTop + 1;        // row for instructions
        int boxesTop = outerTop + 3;       // top of the inner boxes
        int boxesBottom = outerBottom - 2; // bottom of inner boxes
        int bottomPromptRow = outerBottom; // prompt row

        // Clamp in case window is tiny
        if (boxesBottom <= boxesTop + 2)
            boxesBottom = boxesTop + 2;

        // ==============================
        // Title + instructions (no box)
        // ==============================
        mvprintw(titleRow, outerLeft + 1, "Browse Recipes");
        mvprintw(infoRow, outerLeft + 1,
                 "Use Up/Down to select, W/S to scroll details, Q to return.");

        // ==============================
        // Draw inner boxes for columns
        // ==============================
        // Left box coords
        int leftBoxLeft = outerLeft + 1;
        int leftBoxRight = midX - 1;
        int leftBoxTop = boxesTop;
        int leftBoxBottom = boxesBottom;

        // Right box coords
        int rightBoxLeft = midX + 1;
        int rightBoxRight = outerRight - 1;
        int rightBoxTop = boxesTop;
        int rightBoxBottom = boxesBottom;

        // Draw left inner box
        mvhline(leftBoxTop, leftBoxLeft, 0, leftBoxRight - leftBoxLeft + 1);
        mvhline(leftBoxBottom, leftBoxLeft, 0, leftBoxRight - leftBoxLeft + 1);
        mvvline(leftBoxTop, leftBoxLeft, 0, leftBoxBottom - leftBoxTop + 1);
        mvvline(leftBoxTop, leftBoxRight, 0, leftBoxBottom - leftBoxTop + 1);
        mvaddch(leftBoxTop, leftBoxLeft, ACS_ULCORNER);
        mvaddch(leftBoxTop, leftBoxRight, ACS_URCORNER);
        mvaddch(leftBoxBottom, leftBoxLeft, ACS_LLCORNER);
        mvaddch(leftBoxBottom, leftBoxRight, ACS_LRCORNER);

        // Draw right inner box
        mvhline(rightBoxTop, rightBoxLeft, 0, rightBoxRight - rightBoxLeft + 1);
        mvhline(rightBoxBottom, rightBoxLeft, 0, rightBoxRight - rightBoxLeft + 1);
        mvvline(rightBoxTop, rightBoxLeft, 0, rightBoxBottom - rightBoxTop + 1);
        mvvline(rightBoxTop, rightBoxRight, 0, rightBoxBottom - rightBoxTop + 1);
        mvaddch(rightBoxTop, rightBoxLeft, ACS_ULCORNER);
        mvaddch(rightBoxTop, rightBoxRight, ACS_URCORNER);
        mvaddch(rightBoxBottom, rightBoxLeft, ACS_LLCORNER);
        mvaddch(rightBoxBottom, rightBoxRight, ACS_LRCORNER);

        // ==============================
        // LEFT: recipe list inside box
        // ==============================
        int leftContentTop = leftBoxTop + 1;
        int leftContentRows = leftBoxBottom - leftContentTop; // visible rows
        if (leftContentRows < 1)
            leftContentRows = 1;

        // Draw heading
        mvprintw(leftContentTop, leftBoxLeft + 1, "Recipes:");
        int listStartRow = leftContentTop + 1;

        for (int i = 0; i < leftContentRows; ++i)
        {
            int recipeIndex = leftTopIndex + i;
            if (recipeIndex >= static_cast<int>(recipes.size()))
                break;

            int row = listStartRow + i;

            // Highlight selected recipe
            if (recipeIndex == selectedIndex)
                attron(A_REVERSE);

            mvprintw(row, leftBoxLeft + 1, "%s", recipes[recipeIndex]->name.c_str());

            if (recipeIndex == selectedIndex)
                attroff(A_REVERSE);
        }

        // ==============================
        // RIGHT: selected recipe details
        // ==============================
        int rightContentTop = rightBoxTop + 1;
        int rightContentRows = rightBoxBottom - rightContentTop;
        if (rightContentRows < 1)
            rightContentRows = 1;

        // Interior width = distance between rightBoxLeft+1 and rightBoxRight-1 inclusive.
        int maxRightWidth = rightBoxRight - rightBoxLeft - 1;
        if (maxRightWidth < 10)
            maxRightWidth = 10;

        vector<string> detailLines;
        BuildRecipeDisplayLines(*recipes[selectedIndex], maxRightWidth, detailLines);

        int totalDetailLines = static_cast<int>(detailLines.size());

        // Clamp scroll offset so it stays in range
        if (rightScrollOffset < 0)
            rightScrollOffset = 0;
        if (rightScrollOffset > max(0, totalDetailLines - rightContentRows))
            rightScrollOffset = max(0, totalDetailLines - rightContentRows);

        // Draw heading for right box
        mvprintw(rightContentTop, rightBoxLeft + 1, "Details:");
        int detailStartRow = rightContentTop + 1;

        for (int i = 0; i < rightContentRows - 1; ++i)
        {
            int lineIndex = rightScrollOffset + i;
            if (lineIndex >= totalDetailLines)
                break;

            int row = detailStartRow + i;
            mvprintw(row, rightBoxLeft + 1, "%s", detailLines[lineIndex].c_str());
        }

        // ==============================
        // Bottom prompt line
        // ==============================
        mvprintw(bottomPromptRow, outerLeft + 1,
                 "UP/DOWN: select   W/S: scroll details   Q: return");
        refresh();

        // ==============================
        // Handle input (keyboard only)
        // ==============================
        int ch = getch();

        switch (ch)
        {
        case KEY_UP:
            if (selectedIndex > 0)
            {
                selectedIndex--;
                if (selectedIndex < leftTopIndex)
                    leftTopIndex = selectedIndex;
                rightScrollOffset = 0; // reset detail scroll when selection changes
            }
            break;

        case KEY_DOWN:
            if (selectedIndex < static_cast<int>(recipes.size()) - 1)
            {
                selectedIndex++;
                if (selectedIndex >= leftTopIndex + leftContentRows)
                    leftTopIndex = selectedIndex - leftContentRows + 1;
                rightScrollOffset = 0; // reset detail scroll when selection changes
            }
            break;

        case 'w':
        case 'W':
            // Scroll detail view up
            if (rightScrollOffset > 0)
                rightScrollOffset--;
            break;

        case 's':
        case 'S':
            // Scroll detail view down
            if (rightScrollOffset + rightContentRows < totalDetailLines)
                rightScrollOffset++;
            break;

        case 'q':
        case 'Q':
            done = true;
            break;

        default:
            // ignore other keys
            break;
        }
    }
}

// Flow to generate a shopping list using canonical units.
// Steps:
//   1) Ask user which recipes to include (y/n for each recipe).
//   2) Combine all ingredients from selected recipes.
//   3) Subtract what is already in Pantry (canonical units).
//   4) Add missing amounts to ShoppingList.
//   5) Sort the shopping list using merge sort (by category, then name).
//   6) Display the shopping list grouped by category and offer to save it.
void PlanMealsFlowNcurses(const RecipeNameBST &recipeTree,
                          Pantry &pantry,
                          ShoppingList &shoppingList)
{
    DrawFrame();

    // Clear any previous shopping list contents.
    shoppingList.Clear();

    // If there are no recipes in the tree, we cannot plan any meals.
    if (recipeTree.IsEmpty())
    {
        mvprintw(3, 4, "No recipes available to plan meals.");
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // 1) Explain what we are about to do ---
    mvprintw(1, 3, "Plan Meals - Select Recipes");
    mvprintw(3, 4, "For each recipe, press 'y' to include it in the meal plan.");
    mvprintw(4, 4, "Press any other key to skip that recipe.");
    mvprintw(6, 4, "Press any key to begin...");
    refresh();
    getch(); // Wait for user to read instructions

    // Vector of pointers to the recipes the user wants to include.
    vector<const Recipe *> selectedRecipes;

    int row = 8; // Current row used when listing recipes

    // Traverse through all recipes in alphabetical order.
    recipeTree.TraverseInOrder([&](const Recipe &r)
                               {
        // If we are running out of vertical space, pause and clear.
        if (row >= LINES - 3)
        {
            mvprintw(LINES - 2, 4, "Press any key to continue...");
            refresh();
            getch();

            DrawFrame();
            mvprintw(1, 3, "Plan Meals - Select Recipes");
            row = 3;
        }

        // Ask the user if they want to include this recipe.
        mvprintw(row, 4, "Include '%s'? (y/n): ", r.name.c_str());
        refresh();
        int ch = getch();
        row++;

        // If user presses 'y' or 'Y', add this recipe to selection.
        if (ch == 'y' || ch == 'Y')
        {
            selectedRecipes.push_back(&r);
        } });

    // If the user did not select any recipes, show a message and return.
    if (selectedRecipes.empty())
    {
        DrawFrame();
        mvprintw(3, 4, "No recipes selected. Shopping list will be empty.");
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // 2-4) Build shopping list based on selected recipes ---

    // For each selected recipe...
    for (const Recipe *rp : selectedRecipes)
    {
        // Start at the head of the ingredient list.
        IngredientNode *cur = rp->ingredientHead;

        // Walk through every ingredient in the recipe.
        while (cur)
        {
            double canonical = 0.0; // How much of this ingredient we need, in canonical units.
            UnitType type = UnitType::UNKNOWN;

            // Convert the recipe's ingredient amount and unit into canonical units.
            // For example: "2 cups" -> some number of fl oz, "1 lb" -> 16 oz.
            if (!ConvertToCanonical(cur->amount, cur->unit, canonical, type))
            {
                // If conversion fails (unknown unit), skip this ingredient.
                cur = cur->next;
                continue;
            }

            // Check how much of this ingredient we already have in the pantry (canonical units).
            PantryItem *stored = pantry.FindItem(cur->name);
            double available = stored ? stored->canonicalAmount : 0.0;

            // Calculate how much more we need beyond what is in the pantry.
            double missing = canonical - available;

            if (missing > 0)
            {
                // Add this missing amount to the shopping list, combining
                // with any existing entries for the same ingredient.
                shoppingList.AddOrAccumulateItem(cur->name,
                                                 missing,
                                                 type,
                                                 cur->category);
            }

            cur = cur->next; // Move to the next ingredient in the recipe.
        }
    }

    // 5) Sort shopping list using merge sort
    // This uses a linked-list merge sort on ShoppingItemNode and orders
    // items by IngredientCategory, and then by ingredient name.
    shoppingList.SortByCategoryAndName();

    // 6) Display & optionally save the grouped shopping list
    DisplayShoppingListGroupedNcurses(shoppingList);
}

// Displays the shopping list grouped by IngredientCategory using ncurses.
// Categories are printed in a fixed order: Produce, Meat, Baking, Pantry, Beverage, Dairy, Frozen, Other.
// Uses canonical units and UnitTypeToString() to show what units are being used.
void DisplayShoppingListGroupedNcurses(const ShoppingList &shoppingList)
{
    DrawFrame();

    ShoppingItemNode *head = shoppingList.GetHead();

    // If the shopping list is empty, let the user know.
    if (!head)
    {
        mvprintw(3, 4, "Shopping list is empty.");
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // The order in which we want to display categories.
    IngredientCategory orderedCategories[] = {
        IngredientCategory::PRODUCE,
        IngredientCategory::MEAT,
        IngredientCategory::BAKING,
        IngredientCategory::PANTRY,
        IngredientCategory::BEVERAGE,
        IngredientCategory::DAIRY,
        IngredientCategory::FROZEN,
        IngredientCategory::OTHER};

    int row = 1;
    mvprintw(row++, 3, "Shopping List (grouped by category)");
    row++; // blank line

    // For each category, we do a pass through the list and print matching items.
    for (IngredientCategory cat : orderedCategories)
    {
        // Before printing a category header, check for near end-of-screen.
        if (row >= LINES - 3)
        {
            mvprintw(LINES - 2, 4, "Press any key to continue...");
            refresh();
            getch();
            DrawFrame();
            row = 1;
            mvprintw(row++, 3, "Shopping List (cont.)");
            row++;
        }

        // Category header
        mvprintw(row++, 4, "%s:", CategoryToString(cat));

        bool anyInThisCategory = false;

        // Walk the linked list and print all items in this category.
        ShoppingItemNode *current = head;
        while (current)
        {
            const ShoppingItem &item = current->data;
            if (item.category == cat)
            {
                anyInThisCategory = true;

                if (row >= LINES - 3)
                {
                    mvprintw(LINES - 2, 4, "Press any key to continue...");
                    refresh();
                    getch();
                    DrawFrame();
                    row = 1;
                    mvprintw(row++, 3, "Shopping List (cont.)");
                    row++;
                    mvprintw(row++, 4, "%s:", CategoryToString(cat));
                }

                // Print line like: "- flour: 12.00 oz"
                mvprintw(row++, 6, "- %s: %.2f %s",
                         item.name.c_str(),
                         item.canonicalAmount,
                         UnitTypeToString(item.type));
            }
            current = current->next;
        }

        // If no items in this category, show "(none)" underneath.
        if (!anyInThisCategory)
        {
            mvprintw(row++, 6, "(none)");
        }

        row++; // Add a blank line between categories.
    }

    // After printing the grouped list, ask if they want to save to a file.
    mvprintw(LINES - 4, 4, "Save this shopping list to a file? (y/n)");
    refresh();
    int ch = getch();

    if (ch == 'y' || ch == 'Y')
    {
        // Ask for a filename using ncurses.
        DrawFrame();
        mvprintw(1, 3, "Save Shopping List");
        std::string filename = PromptString(3, "Enter filename (e.g., shopping_list.txt):");

        if (filename.empty())
        {
            filename = "shopping_list.txt"; // default name if user types nothing
        }

        bool ok = SaveShoppingListToFile(shoppingList, filename);
        DrawFrame();
        if (ok)
        {
            mvprintw(3, 4, "Shopping list saved to '%s'.", filename.c_str());
        }
        else
        {
            mvprintw(3, 4, "Error: Could not save to '%s'.", filename.c_str());
        }
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
    }
    else
    {
        // User chose not to save; just return.
        mvprintw(LINES - 3, 4, "Press any key to return to main menu...");
        refresh();
        getch();
    }
}

// Saves the shopping list grouped by category to a text file.
// Returns true on success, false on failure.
bool SaveShoppingListToFile(const ShoppingList &shoppingList,
                            const std::string &filename)
{
    std::ofstream out(filename);
    if (!out)
    {
        return false; // Could not open file for writing.
    }

    ShoppingItemNode *head = shoppingList.GetHead();

    if (!head)
    {
        out << "Shopping list is empty.\n";
        return true;
    }

    // Same category order used for display.
    IngredientCategory orderedCategories[] = {
        IngredientCategory::PRODUCE,
        IngredientCategory::MEAT,
        IngredientCategory::BAKING,
        IngredientCategory::PANTRY,
        IngredientCategory::BEVERAGE,
        IngredientCategory::DAIRY,
        IngredientCategory::FROZEN,
        IngredientCategory::OTHER};

    out << "Shopping List (grouped by category)\n\n";

    for (IngredientCategory cat : orderedCategories)
    {
        out << CategoryToString(cat) << ":\n";

        bool anyInThisCategory = false;

        ShoppingItemNode *current = head;
        while (current)
        {
            const ShoppingItem &item = current->data;
            if (item.category == cat)
            {
                anyInThisCategory = true;
                out << "  - " << item.name
                    << ": " << item.canonicalAmount
                    << " " << UnitTypeToString(item.type)
                    << "\n";
            }
            current = current->next;
        }

        if (!anyInThisCategory)
        {
            out << "  (none)\n";
        }

        out << "\n"; // blank line between categories
    }

    return true;
}

// Flow to display pantry contents in a table layout using ncurses.
// Columns: Ingredient | Amount (with units) | Category.
// Supports simple paging if there are more rows than fit on the screen.
void ViewPantryFlowNcurses(const Pantry &pantry)
{
    DrawFrame(); // Clear the screen and draw the border.

    int row = 1; // Current row to print on.

    mvprintw(row++, 3, "Pantry Contents");
    row++; // Blank line for spacing.

    // If the pantry is logically empty, we try to detect it by attempting iteration.
    // We'll keep track if we saw any items at all.
    bool hasItems = false;

    // Print table header.
    mvprintw(row, 3, "Ingredient");
    mvprintw(row, 25, "Amount");
    mvprintw(row, 40, "Category");
    row += 2; // Move down for first data row.

    // Use the Pantry's ForEachItem helper to visit each pantry item.
    pantry.ForEachItem([&](const string &name, const PantryItem &item)
                       {
        hasItems = true; // We saw at least one item.

        // If we're close to the bottom, pause and page.
        if (row >= LINES - 3)
        {
            mvprintw(LINES - 2, 3, "Press any key to see more...");
            refresh();
            getch();

            // After paging, redraw the frame and header.
            DrawFrame();
            row = 1;
            mvprintw(row++, 3, "Pantry Contents");
            row++;
            mvprintw(row, 3,  "Ingredient");
            mvprintw(row, 25, "Amount");
            mvprintw(row, 40, "Category");
            row += 2;
        }

        // Build an amount string based on canonical units and type.
        // We display canonicalAmount with the appropriate unit label.
        string amountStr;
        // Format with limited precision.
        char buf[64];

        if (item.type == UnitType::MASS)
        {
            // MASS: stored as ounces.
            snprintf(buf, sizeof(buf), "%.2f oz", item.canonicalAmount);
            amountStr = buf;
        }
        else if (item.type == UnitType::VOLUME)
        {
            // VOLUME: stored as fluid ounces.
            snprintf(buf, sizeof(buf), "%.2f fl oz", item.canonicalAmount);
            amountStr = buf;
        }
        else if (item.type == UnitType::COUNT)
        {
            snprintf(buf, sizeof(buf), "%.2f (count)", item.canonicalAmount);
            amountStr = buf;
        }
        else
        {
            snprintf(buf, sizeof(buf), "%.2f (unknown)", item.canonicalAmount);
            amountStr = buf;
        }

        string categoryStr = CategoryToString(item.category);

        // Print each column: ingredient name, amount, and category.
        mvprintw(row, 3,  "%s", name.c_str());
        mvprintw(row, 25, "%s", amountStr.c_str());
        mvprintw(row, 40, "%s", categoryStr.c_str());
        row++; });

    if (!hasItems)
    {
        // If we never saw any items, show an "empty" message.
        mvprintw(row, 3, "Pantry is empty.");
        row += 2;
    }

    mvprintw(LINES - 2, 3, "Press any key to return to main menu...");
    refresh();
    getch();
}

// Flow to add pantry items using ncurses UI.
// Allows the user to repeatedly add items (name, amount, unit, category)
// to the Pantry hash table.
void AddPantryItemFlowNcurses(Pantry &pantry)
{
    bool adding = true; // Controls the loop for adding multiple items.

    while (adding)
    {
        // First, show current pantry contents in a simple way,
        // so the user sees what they already have.
        ViewPantryFlowNcurses(pantry); // Reuse the view function for context.

        // Prompt user whether they want to add a new item.
        DrawFrame();
        mvprintw(1, 3, "Add Pantry Item");
        mvprintw(3, 4, "Add a new item to the pantry? (y/n)");
        refresh();

        int ch = getch();
        if (ch == 'n' || ch == 'N')
        {
            // User does not want to add more items; exit the loop.
            break;
        }
        if (ch != 'y' && ch != 'Y')
        {
            // For any other key, ask again.
            continue;
        }

        // Screen for collecting new pantry item details.
        DrawFrame();
        int row = 1;

        mvprintw(row++, 3, "Add Pantry Item");

        // Ask for ingredient name.
        string name = PromptString(row, "Ingredient name:");
        row += 3; // Leave a few lines for the next prompts.

        if (name.empty())
        {
            mvprintw(row, 4, "Name cannot be empty. Press any key to continue.");
            refresh();
            getch();
            continue;
        }

        // Ask for amount (numeric).
        double amount = PromptDouble(row, "Amount (number):");
        row += 3;

        // Ask for unit (string, e.g., oz, cups, tsp).
        string unit = PromptString(row, "Unit (e.g., oz, cups, tsp):");
        row += 3;

        // Ask for category using same category menu as ingredients.
        IngredientCategory category = PromptIngredientCategoryNcurses(row);

        // Add or update the ingredient in the pantry.
        // Pantry will convert (amount, unit) into canonical units internally.
        pantry.AddOrUpdateIngredient(name, amount, unit, category);

        DrawFrame();
        mvprintw(3, 4, "Pantry item \"%s\" updated/added!", name.c_str());
        mvprintw(5, 4, "Press any key to continue...");
        refresh();
        getch();
    }
}

// Flow to search for recipes by ingredient using the RecipeIngredientGraph.
// This displays a simple UI where the user enters an ingredient name, and
// we show all recipes that use that ingredient.
void SearchRecipesByIngredientFlowNcurses(const RecipeIngredientGraph &recipeGraph)
{
    // Clear the screen and draw the frame.
    DrawFrame();

    // Show a title for this screen.
    mvprintw(1, 3, "Search Recipes by Ingredient");

    // Prompt the user for the ingredient name using our ncurses input helper.
    // We use row = 3 so the prompt appears near the top.
    string ingredientName = PromptString(3, "Enter ingredient name to search:");

    // If the user did not type anything, show a message and return.
    if (ingredientName.empty())
    {
        DrawFrame();
        mvprintw(3, 4, "Ingredient name cannot be empty.");
        mvprintw(5, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // Use the graph to find all recipes that use this ingredient.
    // GetRecipesByIngredient returns a std::vector<std::string> of recipe names.
    vector<string> recipes = recipeGraph.GetRecipesByIngredient(ingredientName);

    // Clear and redraw the frame to show results cleanly.
    DrawFrame();

    int row = 1; // Track the current printing row.
    mvprintw(row++, 3, "Ingredient search: \"%s\"", ingredientName.c_str());
    row++; // Blank line for spacing.

    // If no recipes were found for this ingredient, inform the user.
    if (recipes.empty())
    {
        mvprintw(row++, 4, "No recipes use this ingredient.");
        mvprintw(row + 1, 4, "Press any key to return to main menu...");
        refresh();
        getch();
        return;
    }

    // If we reach here, we have at least one matching recipe.
    mvprintw(row++, 3, "Recipes that use this ingredient:");
    row++;

    // Loop over each recipe name in the results and display it.
    for (size_t i = 0; i < recipes.size() && row < LINES - 3; ++i)
    {
        // Print each recipe with a bullet and 1-based index.
        mvprintw(row++, 5, "%zu) %s", i + 1, recipes[i].c_str());
    }

    // If there were more recipes than we could fit on the screen, show a note.
    if (recipes.size() > static_cast<size_t>(LINES - 3 - row))
    {
        mvprintw(row++, 5, "...and more not shown (screen too small).");
    }

    // Final message at the bottom: tell the user how to go back.
    mvprintw(LINES - 3, 4, "Press any key to return to main menu...");
    refresh(); // Draw everything to the screen.
    getch();   // Wait for a key press before returning.
}
