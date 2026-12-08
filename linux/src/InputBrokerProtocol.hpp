#pragma once
#ifndef KUROCAT_INPUT_BROKER_PROTOCOL_HPP
#define KUROCAT_INPUT_BROKER_PROTOCOL_HPP

#include <cstdint>

constexpr uint32_t KUROCAT_INPUT_BROKER_MAGIC = 0x4b434950; // "KCIP"
constexpr uint16_t KUROCAT_INPUT_BROKER_VERSION = 2;

enum class InputBrokerMessageType : uint16_t {
    State = 1,
    Suspended = 2,
};

constexpr uint32_t KUROCAT_INPUT_BROKER_FLAG_ACTIVE = 1u;
constexpr unsigned KUROCAT_INPUT_BROKER_KEY_WORDS = 4;

/// A minimized animation-state packet. It contains supported physical-key
/// states and pointer deltas, never raw input_event records or device IDs.
struct InputBrokerMessage {
    uint32_t magic = KUROCAT_INPUT_BROKER_MAGIC;
    uint16_t version = KUROCAT_INPUT_BROKER_VERSION;
    uint16_t type = static_cast<uint16_t>(InputBrokerMessageType::State);
    uint64_t pressedKeys[KUROCAT_INPUT_BROKER_KEY_WORDS] = {};
    uint32_t mouseButtons = 0;
    int32_t relativeX = 0;
    int32_t relativeY = 0;
    uint32_t flags = 0;
};

static_assert(sizeof(InputBrokerMessage) == 56, "input broker protocol layout changed");

#endif
