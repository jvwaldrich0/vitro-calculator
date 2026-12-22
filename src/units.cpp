// SPDX-License-Identifier: GPL-3.0-or-later
#include "units.h"

#include <QCoreApplication>

const QList<UnitCategory> &unitCategories()
{
    static const QList<UnitCategory> categories{
        {"currency", QT_TRANSLATE_NOOP("Units", "Currency"), 0, 2,
         {{"USD", "USD", QT_TRANSLATE_NOOP("Units", "US dollar")}, {"EUR", "EUR", QT_TRANSLATE_NOOP("Units", "Euro")}, {"BRL", "BRL", QT_TRANSLATE_NOOP("Units", "Brazilian real")}, {"GBP", "GBP", QT_TRANSLATE_NOOP("Units", "Pound sterling")},
          {"JPY", "JPY", QT_TRANSLATE_NOOP("Units", "Japanese yen")}, {"CHF", "CHF", QT_TRANSLATE_NOOP("Units", "Swiss franc")}, {"CAD", "CAD", QT_TRANSLATE_NOOP("Units", "Canadian dollar")}, {"AUD", "AUD", QT_TRANSLATE_NOOP("Units", "Australian dollar")},
          {"CNY", "CNY", QT_TRANSLATE_NOOP("Units", "Chinese yuan")}, {"ARS", "ARS", QT_TRANSLATE_NOOP("Units", "Argentine peso")}, {"CLP", "CLP", QT_TRANSLATE_NOOP("Units", "Chilean peso")}, {"COP", "COP", QT_TRANSLATE_NOOP("Units", "Colombian peso")},
          {"MXN", "MXN", QT_TRANSLATE_NOOP("Units", "Mexican peso")}, {"PYG", "PYG", QT_TRANSLATE_NOOP("Units", "Paraguayan guarani")}, {"UYU", "UYU", QT_TRANSLATE_NOOP("Units", "Uruguayan peso")}, {"INR", "INR", QT_TRANSLATE_NOOP("Units", "Indian rupee")},
          {"KRW", "KRW", QT_TRANSLATE_NOOP("Units", "South Korean won")}, {"SEK", "SEK", QT_TRANSLATE_NOOP("Units", "Swedish krona")}, {"NOK", "NOK", QT_TRANSLATE_NOOP("Units", "Norwegian krone")}, {"DKK", "DKK", QT_TRANSLATE_NOOP("Units", "Danish krone")},
          {"PLN", "PLN", QT_TRANSLATE_NOOP("Units", "Polish złoty")}, {"CZK", "CZK", QT_TRANSLATE_NOOP("Units", "Czech koruna")}, {"TRY", "TRY", QT_TRANSLATE_NOOP("Units", "Turkish lira")}, {"ZAR", "ZAR", QT_TRANSLATE_NOOP("Units", "South African rand")},
          {"BTC", "BTC", QT_TRANSLATE_NOOP("Units", "Bitcoin")}}},
        {"length", QT_TRANSLATE_NOOP("Units", "Length"), 2, 6,
         {{"mm", "mm", QT_TRANSLATE_NOOP("Units", "Millimetre")}, {"cm", "cm", QT_TRANSLATE_NOOP("Units", "Centimetre")}, {"m", "m", QT_TRANSLATE_NOOP("Units", "Metre")}, {"km", "km", QT_TRANSLATE_NOOP("Units", "Kilometre")}, {"µm", "um", QT_TRANSLATE_NOOP("Units", "Micrometre")},
          {"in", "inch", QT_TRANSLATE_NOOP("Units", "Inch")}, {"ft", "ft", QT_TRANSLATE_NOOP("Units", "Foot")}, {"yd", "yd", QT_TRANSLATE_NOOP("Units", "Yard")}, {"mi", "mile", QT_TRANSLATE_NOOP("Units", "Mile")}, {"nmi", "nautical_mile", QT_TRANSLATE_NOOP("Units", "Nautical mile")},
          {"ly", "lightyear", QT_TRANSLATE_NOOP("Units", "Light-year")}}},
        {"mass", QT_TRANSLATE_NOOP("Units", "Weight"), 1, 4,
         {{"g", "g", QT_TRANSLATE_NOOP("Units", "Gram")}, {"kg", "kg", QT_TRANSLATE_NOOP("Units", "Kilogram")}, {"mg", "mg", QT_TRANSLATE_NOOP("Units", "Milligram")}, {"t", "tonne", QT_TRANSLATE_NOOP("Units", "Tonne")}, {"lb", "lb", QT_TRANSLATE_NOOP("Units", "Pound")},
          {"oz", "oz", QT_TRANSLATE_NOOP("Units", "Ounce")}, {"st", "stone", QT_TRANSLATE_NOOP("Units", "Stone")}, {"@", "(15 kg)", QT_TRANSLATE_NOOP("Units", "Arroba (15 kg)")}}},
        {"temperature", QT_TRANSLATE_NOOP("Units", "Temperature"), 0, 1,
         {{"°C", "°C", QT_TRANSLATE_NOOP("Units", "Celsius")}, {"°F", "°F", QT_TRANSLATE_NOOP("Units", "Fahrenheit")}, {"K", "K", QT_TRANSLATE_NOOP("Units", "Kelvin")}}},
        {"area", QT_TRANSLATE_NOOP("Units", "Area"), 0, 3,
         {{"m²", "m^2", QT_TRANSLATE_NOOP("Units", "Square metre")}, {"cm²", "cm^2", QT_TRANSLATE_NOOP("Units", "Square centimetre")}, {"km²", "km^2", QT_TRANSLATE_NOOP("Units", "Square kilometre")}, {"ha", "hectare", QT_TRANSLATE_NOOP("Units", "Hectare")},
          {"ft²", "ft^2", QT_TRANSLATE_NOOP("Units", "Square foot")}, {"in²", "inch^2", QT_TRANSLATE_NOOP("Units", "Square inch")}, {"mi²", "mile^2", QT_TRANSLATE_NOOP("Units", "Square mile")}, {"ac", "acre", QT_TRANSLATE_NOOP("Units", "Acre")}}},
        {"volume", QT_TRANSLATE_NOOP("Units", "Volume"), 1, 4,
         {{"mL", "mL", QT_TRANSLATE_NOOP("Units", "Millilitre")}, {"L", "L", QT_TRANSLATE_NOOP("Units", "Litre")}, {"m³", "m^3", QT_TRANSLATE_NOOP("Units", "Cubic metre")}, {"cm³", "cm^3", QT_TRANSLATE_NOOP("Units", "Cubic centimetre")},
          {"gal", "gallon", QT_TRANSLATE_NOOP("Units", "US gallon")}, {"qt", "liquid_quart", QT_TRANSLATE_NOOP("Units", "US quart")}, {"pt", "liquid_pint", QT_TRANSLATE_NOOP("Units", "US pint")}, {"cup", "cup", QT_TRANSLATE_NOOP("Units", "US cup")},
          {"fl oz", "floz", QT_TRANSLATE_NOOP("Units", "US fluid ounce")}, {"tbsp", "tablespoon", QT_TRANSLATE_NOOP("Units", "Tablespoon")}, {"tsp", "teaspoon", QT_TRANSLATE_NOOP("Units", "Teaspoon")}}},
        {"speed", QT_TRANSLATE_NOOP("Units", "Speed"), 0, 1,
         {{"km/h", "km/h", QT_TRANSLATE_NOOP("Units", "Kilometre per hour")}, {"m/s", "m/s", QT_TRANSLATE_NOOP("Units", "Metre per second")}, {"mph", "mile/h", QT_TRANSLATE_NOOP("Units", "Mile per hour")}, {"kn", "knot", QT_TRANSLATE_NOOP("Units", "Knot")},
          {"ft/s", "ft/s", QT_TRANSLATE_NOOP("Units", "Foot per second")}}},
        {"fuel", QT_TRANSLATE_NOOP("Units", "Fuel economy"), 0, 1,
         {{"km/L", "km/L", QT_TRANSLATE_NOOP("Units", "Kilometre per litre")}, {"L/100 km", "L/(100 km)", QT_TRANSLATE_NOOP("Units", "Litre per 100 km")}, {"mpg", "mile/gallon", QT_TRANSLATE_NOOP("Units", "Mile per US gallon")}}},
        {"time", QT_TRANSLATE_NOOP("Units", "Time"), 2, 1,
         {{"s", "s", QT_TRANSLATE_NOOP("Units", "Second")}, {"min", "min", QT_TRANSLATE_NOOP("Units", "Minute")}, {"h", "h", QT_TRANSLATE_NOOP("Units", "Hour")}, {"d", "day", QT_TRANSLATE_NOOP("Units", "Day")}, {"wk", "week", QT_TRANSLATE_NOOP("Units", "Week")},
          {"mo", "month", QT_TRANSLATE_NOOP("Units", "Month")}, {"yr", "year", QT_TRANSLATE_NOOP("Units", "Year")}, {"ms", "ms", QT_TRANSLATE_NOOP("Units", "Millisecond")}}},
        {"data", QT_TRANSLATE_NOOP("Units", "Data"), 3, 7,
         {{"bit", "bit", QT_TRANSLATE_NOOP("Units", "Bit")}, {"B", "byte", QT_TRANSLATE_NOOP("Units", "Byte")}, {"kB", "kilobyte", QT_TRANSLATE_NOOP("Units", "Kilobyte")}, {"MB", "megabyte", QT_TRANSLATE_NOOP("Units", "Megabyte")}, {"GB", "gigabyte", QT_TRANSLATE_NOOP("Units", "Gigabyte")},
          {"TB", "terabyte", QT_TRANSLATE_NOOP("Units", "Terabyte")}, {"KiB", "kibibyte", QT_TRANSLATE_NOOP("Units", "Kibibyte")}, {"MiB", "mebibyte", QT_TRANSLATE_NOOP("Units", "Mebibyte")}, {"GiB", "gibibyte", QT_TRANSLATE_NOOP("Units", "Gibibyte")},
          {"TiB", "tebibyte", QT_TRANSLATE_NOOP("Units", "Tebibyte")}, {"Mbit", "megabit", QT_TRANSLATE_NOOP("Units", "Megabit")}, {"Gbit", "gigabit", QT_TRANSLATE_NOOP("Units", "Gigabit")}}},
        {"energy", QT_TRANSLATE_NOOP("Units", "Energy"), 3, 1,
         {{"J", "J", QT_TRANSLATE_NOOP("Units", "Joule")}, {"kJ", "kJ", QT_TRANSLATE_NOOP("Units", "Kilojoule")}, {"kcal", "kcal", QT_TRANSLATE_NOOP("Units", "Kilocalorie")}, {"kWh", "kW*h", QT_TRANSLATE_NOOP("Units", "Kilowatt-hour")}, {"Wh", "W*h", QT_TRANSLATE_NOOP("Units", "Watt-hour")},
          {"BTU", "Btu", QT_TRANSLATE_NOOP("Units", "British thermal unit")}, {"eV", "eV", QT_TRANSLATE_NOOP("Units", "Electronvolt")}}},
        {"power", QT_TRANSLATE_NOOP("Units", "Power"), 1, 2,
         {{"W", "W", QT_TRANSLATE_NOOP("Units", "Watt")}, {"kW", "kW", QT_TRANSLATE_NOOP("Units", "Kilowatt")}, {"hp", "horsepower", QT_TRANSLATE_NOOP("Units", "Horsepower")}, {"cv", "(735.49875 W)", QT_TRANSLATE_NOOP("Units", "Metric horsepower")},
          {"BTU/h", "Btu/h", QT_TRANSLATE_NOOP("Units", "BTU per hour")}}},
        {"pressure", QT_TRANSLATE_NOOP("Units", "Pressure"), 1, 2,
         {{"Pa", "Pa", QT_TRANSLATE_NOOP("Units", "Pascal")}, {"bar", "bar", QT_TRANSLATE_NOOP("Units", "Bar")}, {"psi", "psi", QT_TRANSLATE_NOOP("Units", "Pound per square inch")}, {"atm", "atm", QT_TRANSLATE_NOOP("Units", "Atmosphere")},
          {"kPa", "kPa", QT_TRANSLATE_NOOP("Units", "Kilopascal")}, {"mmHg", "(133.322387415 Pa)", QT_TRANSLATE_NOOP("Units", "Millimetre of mercury")}}},
        {"angle", QT_TRANSLATE_NOOP("Units", "Angle"), 0, 1,
         {{"°", "deg", QT_TRANSLATE_NOOP("Units", "Degree")}, {"rad", "rad", QT_TRANSLATE_NOOP("Units", "Radian")}, {"grad", "gra", QT_TRANSLATE_NOOP("Units", "Gradian")}, {"rev", "(360 deg)", QT_TRANSLATE_NOOP("Units", "Turn")}}},
    };
    return categories;
}
