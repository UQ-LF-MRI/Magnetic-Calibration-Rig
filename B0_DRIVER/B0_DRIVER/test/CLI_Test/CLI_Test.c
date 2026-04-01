//
// Created by uqhkrek on 30/06/2025.
//

#include "../CLI Test.h"
#include "unity_fixture.h"


TEST_GROUP(CLI);

TEST_SETUP(CLI) {

}

TEST_TEAR_DOWN(CLI) {}

TEST(CLI, HelloUnity) {
    TEST_FAIL_MESSAGE("Hello World!");
}

static void RunAllTests(void) {
    RUN_TEST_CASE(CLI, HelloUnity);
}


int main(int argc, char** argv) {
    return UnityMain(argc, argv, RunAllTests);
}