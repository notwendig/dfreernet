/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../../src/can_socket.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <atomic>
#include <fstream>
#include <iostream>
#include <sstream>

namespace detail_config_probe_test {
struct FakeTransport;

struct Result;
} // namespace detail_config_probe_test

namespace detail_config_probe_test {}
using namespace detail_config_probe_test;
namespace detail_config_probe_test {}
using namespace detail_config_probe_test;

namespace detail_config_probe_test {
/** @brief Simulated discovery and transfer outcomes. */
enum class Scenario { /** @brief Sparse state or value. */ Sparse,
                      /** @brief Silent state or value. */ Silent,
                      /** @brief Transfer timeout state or value. */ TransferTimeout,
                      /** @brief Transport error state or value. */ TransportError };
extern Scenario scenario;
extern std::vector<rnet::CanFrame> requests;
} // namespace detail_config_probe_test

/**
 * @brief Runs the configuration CLI against the test-supplied transport factories.
 * @param argc Number of command-line arguments.
 * @param argv Borrowed command-line arguments.
 * @return The CLI exit status; zero denotes success.
 */
int configuration_helper_main(int argc, char **argv);
