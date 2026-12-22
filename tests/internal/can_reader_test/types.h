/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../../src/can/CanFrame.h"
#include "../../../src/can/CanRepositoryReader.h"
#include "../../../src/can/CanResponseTimeout.h"
#include "../../../src/can/CanTransport.h"
#include "../../../src/can/PopRejected.h"
#include "../../../src/can/RepositoryAcquireRejected.h"
#include "../../../src/can_reader.h"
#include <fstream>
#include <iostream>
#include <sstream>

struct Entry;
struct RecordedTransport;

using namespace rnet;
