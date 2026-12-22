/**
 * @file repository_target_test.cpp
 * @brief Repository target test operations.
 */
#include "internal/repository_target_test/functions.h"
// Reuse the fake repository; this test opens no CAN socket.

#include "../src/document/RepositoryTarget.h"
#include "../src/qt/controller_write_result.h"
#include "../src/repository_read_policy.h"
#include "../src/repository_target.h"
#include "../src/runtime_resources.h"
#include <QtTest>

/** @brief Implementation details for detail_repository_target_test. */

using namespace detail_repository_target_test;

QTEST_GUILESS_MAIN(RepositoryTargetTest)
