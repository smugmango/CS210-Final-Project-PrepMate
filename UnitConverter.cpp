// File: UnitConverter.cpp - Implementation of unit conversion helpers.

#include "UnitConverter.h"
#include <algorithm> // std::transform
#include <cctype>  // std::tolower

// Helper to lowercase a unit string so comparisons are consistent.
static std::string ToLower(const std::string &s)
{
    std::string result = s;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c)
                   { return static_cast<char>(std::tolower(c)); });
    return result;
}

UnitType GetUnitType(const std::string &unit)
{
    std::string u = ToLower(unit);

    // Volume units (canonical: fluid ounces)
    if (u == "tsp" || u == "teaspoon" || u == "teaspoons" ||
        u == "tbsp" || u == "tablespoon" || u == "tablespoons" ||
        u == "cup" || u == "cups" ||
        u == "floz" || u == "fl_oz" || u == "fl-oz" ||
        u == "ml" || u == "l" || u == "litre" || u == "liter")
    {
        return UnitType::VOLUME;
    }

    // Mass units (canonical: ounces)
    if (u == "oz" || u == "ounce" || u == "ounces" ||
        u == "lb" || u == "lbs" || u == "pound" || u == "pounds" ||
        u == "g" || u == "gram" || u == "grams" ||
        u == "kg" || u == "kilogram" || u == "kilograms")
    {
        return UnitType::MASS;
    }

    // Count-like units you might decide to support as COUNT.
    // You can expand or remove these depending on how you use units.
    if (u == "count" || u == "piece" || u == "pieces")
    {
        return UnitType::COUNT;
    }

    return UnitType::UNKNOWN;
}

// Internal helpers for the numeric conversions.
// Volume: canonical is fluid ounces.
static bool VolumeToCanonical(double amount, const std::string &unit, double &outFlOz)
{
    std::string u = ToLower(unit);

    if (u == "tsp" || u == "teaspoon" || u == "teaspoons")
    {
        // 1 Tbsp = 3 tsp, 1 cup = 16 Tbsp, 1 cup = 8 fl oz
        // => 1 tsp = 1/6 fl oz
        outFlOz = amount / 6.0;
        return true;
    }
    else if (u == "tbsp" || u == "tablespoon" || u == "tablespoons")
    {
        // 1 Tbsp = 0.5 fl oz
        outFlOz = amount * 0.5;
        return true;
    }
    else if (u == "cup" || u == "cups")
    {
        // 1 cup = 8 fl oz
        outFlOz = amount * 8.0;
        return true;
    }
    else if (u == "floz" || u == "fl_oz" || u == "fl-oz")
    {
        outFlOz = amount; // Already in fl oz
        return true;
    }
    else if (u == "ml")
    {
        // 1 fl oz ≈ 29.5735 ml
        outFlOz = amount / 29.5735;
        return true;
    }
    else if (u == "l" || u == "litre" || u == "liter")
    {
        // 1 L ≈ 33.814 fl oz
        outFlOz = amount * 33.814;
        return true;
    }

    return false; // Unknown volume unit
}

// MASS: canonical is ounces (oz).
static bool MassToCanonical(double amount, const std::string &unit, double &outOz)
{
    std::string u = ToLower(unit);

    if (u == "oz" || u == "ounce" || u == "ounces")
    {
        outOz = amount;
        return true;
    }
    else if (u == "lb" || u == "lbs" || u == "pound" || u == "pounds")
    {
        // 1 lb = 16 oz
        outOz = amount * 16.0;
        return true;
    }
    else if (u == "g" || u == "gram" || u == "grams")
    {
        // 1 oz ≈ 28.3495 g
        outOz = amount / 28.3495;
        return true;
    }
    else if (u == "kg" || u == "kilogram" || u == "kilograms")
    {
        // 1 kg ≈ 35.274 oz
        outOz = amount * 35.274;
        return true;
    }

    return false;
}

// Converts (amount, unit) into a canonical value in ounces or fluid ounces,
bool ConvertToCanonical(double amount,
                        const std::string &unit,
                        double &canonicalAmount,
                        UnitType &outType)
{
    UnitType type = GetUnitType(unit);

    if (type == UnitType::VOLUME)
    {
        double flOz = 0.0;
        if (!VolumeToCanonical(amount, unit, flOz))
        {
            return false;
        }
        canonicalAmount = flOz;
        outType = UnitType::VOLUME;
        return true;
    }
    else if (type == UnitType::MASS)
    {
        double oz = 0.0;
        if (!MassToCanonical(amount, unit, oz))
        {
            return false;
        }
        canonicalAmount = oz;
        outType = UnitType::MASS;
        return true;
    }
    else if (type == UnitType::COUNT)
    {
        // For COUNT, we just store the number itself.
        canonicalAmount = amount;
        outType = UnitType::COUNT;
        return true;
    }

    // UNKNOWN
    return false;
}

// Inverse conversions for printing, if you want to show a specific unit.
static bool CanonicalToVolume(double flOz, const std::string &unit, double &outAmount)
{
    std::string u = ToLower(unit);

    if (u == "tsp" || u == "teaspoon" || u == "teaspoons")
    {
        // 1 tsp = 1/6 fl oz
        outAmount = flOz * 6.0;
        return true;
    }
    else if (u == "tbsp" || u == "tablespoon" || u == "tablespoons")
    {
        outAmount = flOz / 0.5; // 1 Tbsp = 0.5 fl oz
        return true;
    }
    else if (u == "cup" || u == "cups")
    {
        outAmount = flOz / 8.0;
        return true;
    }
    else if (u == "floz" || u == "fl_oz" || u == "fl-oz")
    {
        outAmount = flOz;
        return true;
    }
    else if (u == "ml")
    {
        outAmount = flOz * 29.5735;
        return true;
    }
    else if (u == "l" || u == "litre" || u == "liter")
    {
        outAmount = flOz / 33.814;
        return true;
    }

    return false;
}

static bool CanonicalToMass(double oz, const std::string &unit, double &outAmount)
{
    std::string u = ToLower(unit);

    if (u == "oz" || u == "ounce" || u == "ounces")
    {
        outAmount = oz;
        return true;
    }
    else if (u == "lb" || u == "lbs" || u == "pound" || u == "pounds")
    {
        outAmount = oz / 16.0;
        return true;
    }
    else if (u == "g" || u == "gram" || u == "grams")
    {
        outAmount = oz * 28.3495;
        return true;
    }
    else if (u == "kg" || u == "kilogram" || u == "kilograms")
    {
        outAmount = oz / 35.274;
        return true;
    }

    return false;
}

bool ConvertFromCanonical(double canonicalAmount,
                          UnitType type,
                          const std::string &targetUnit,
                          double &convertedAmount)
{
    if (type == UnitType::VOLUME)
    {
        return CanonicalToVolume(canonicalAmount, targetUnit, convertedAmount);
    }
    else if (type == UnitType::MASS)
    {
        return CanonicalToMass(canonicalAmount, targetUnit, convertedAmount);
    }
    else if (type == UnitType::COUNT)
    {
        // For COUNT, no real "conversion" – we just return the count.
        convertedAmount = canonicalAmount;
        return true;
    }

    return false; // UNKNOWN
}
