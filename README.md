<div align="center">

<img src="data/icon.svg" alt="" width="96">

# Vitro Calculator

**A calculator of dark and light glass for KDE Plasma 6.**

![KDE Plasma 6](https://img.shields.io/badge/KDE_Plasma-6-1D99F3?logo=kde&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)
[![GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-green)](LICENSE)

<a href="docs/demo.mp4"><img src="docs/demo.webp" alt="21-second tour: the result appears while you type, the scientific, programmer and converter modes, an exact chain with the history, and the dark and light glass" width="100%"></a>

</div>

Made to sit next to [Vitro](https://github.com/jvwaldrich0/vitro) and [Dynamic Island](https://github.com/jvwaldrich0/dynamic-island). It works with any Plasma theme, and follows your colors and accent.

- **Basic**: you write the whole expression and see the result while you type. `200 + 10%` is 220, `15% of 200` is 30.
- **Scientific**: trigonometry and its inverses, hyperbolic functions, logarithms, roots, factorials, memory, and equations such as `x^2 = 9`.
- **Programmer**: hexadecimal, decimal, octal and binary at once, 8 to 64 bits, signed or not, bitwise operators, and bits that you flip with a click.
- **Converter**: 14 kinds of units, with 25 currencies. Typing `5 ft to cm` in the other modes works too.
- **History** that stays between sessions, on the side.
- **Exact chains**: `1 ÷ 3`, then `× 3`, is 1.
- **Any keyboard**: the point and the comma both write your decimal separator, and pasted numbers are understood in either format.

<div align="center">
<img src="docs/dark.webp" alt="The basic, scientific, programmer and converter calculators in dark glass" width="860">
<img src="docs/light.webp" alt="The same calculators in light glass" width="860">
</div>

## Install

You need Qt 6.8 or later, KWindowSystem 6, [libqalculate](https://qalculate.github.io) 5 or later, CMake and a C++20 compiler. On Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake qt6-declarative qt6-tools kwindowsystem libqalculate
git clone https://github.com/jvwaldrich0/vitro-calculator
cd vitro-calculator
./install.sh
```

It installs for your user only, in `~/.local`. In the menu its name is the word for calculator in your language. `./install.sh --remove` takes it out.

## Keyboard

| Keys | |
|---|---|
| `Ctrl+1` to `Ctrl+4` | Basic, scientific, programmer, converter |
| `Enter` or `=` | Calculate |
| `Esc` | Clear |
| `Ctrl+Z` | Undo |
| `Ctrl+C` | Copy the selection or, without one, the result |
| `Ctrl+H` | History |
| `;` | Separates the arguments of a function: `log(8; 2)` |
| `&` `\|` `^` `~` `<` `>` `%` | AND, OR, XOR, NOT, shifts and MOD, in the programmer mode |

## Exchange rates

The calculator only uses the network when you press the update button next to the date of the rates. libqalculate then downloads them from its sources, such as the European Central Bank.

## Status

Early, and developed on one machine: Arch Linux, Plasma 6.7, Qt 6.12, X11. It is meant for Wayland too, but hasn't been verified there yet. The interface is in English, Portuguese and Spanish; to add a language, copy a file in `i18n/`.

```sh
cmake -B build && cmake --build build && ctest --test-dir build
```

## License

[GPL-3.0-or-later](LICENSE). See [AUTHORS](AUTHORS) for the projects it relies on.
