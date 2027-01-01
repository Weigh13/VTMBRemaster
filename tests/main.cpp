#define DOCTEST_CONFIG_IMPLEMENT
#include "openbl/sim/original_rules.hpp"

#include <doctest/doctest.h>

// OpenBL's own rules are tested as they are; this fork plays by the
// original's (tests/test_original_rules.cpp).
int main(int argc, char** argv) {
    openbl::sim::original_rules = false;
    return doctest::Context(argc, argv).run();
}
