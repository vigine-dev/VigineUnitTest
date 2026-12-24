// A case that asks a library built into another folder than this program.
#include <vigine/unittest/unittest.h>

#include <neighbour_export.h>

#include <iostream>

NEIGHBOUR_EXPORT int askTheNeighbour();

VIGINE_TEST(Neighbour, IsFound) { std::cout << "the neighbour says " << askTheNeighbour() << "\n"; }
