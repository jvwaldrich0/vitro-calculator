// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>

struct Unit {
    const char *symbol; // shown, and unique in its category
    const char *engine; // what libqalculate calls it
    const char *name;   // translated in the context "Units"
};

struct UnitCategory {
    const char *id;
    const char *name;
    int from, to; // units it opens with
    QList<Unit> units;
};

const QList<UnitCategory> &unitCategories();
