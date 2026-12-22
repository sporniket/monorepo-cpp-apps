// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 David SPORN
// ---
// This is part of **term library by sporniket**.
// A collection of utilities for writing terminal-hosted applications.
// ---
// @since v0.0.4

// standard libs
#include <expected>

// testing framework
#include <catch2/catch_test_macros.hpp>

// project

// ================[ BEGIN movable code ]==================
#include <cstddef>
#include <memory>
#include <variant>
#include <vector>

namespace cmspk {
namespace emul68k {

// forward declarations
class Io16;
class Runner16;
class Arbiter16;
class AddressDecoder;
class Bus16;

struct Millisec {
    uint64_t value;
};

// Interfaces
/**
 * Marking interface, a device attached to a Bus16 **MUST** be a public sublclass of Device16.
 */
class Device16 {
  public: virtual ~Device16() noexcept = default ;
};

/**
 * Device tasked with peripheral I/O.
 *
 * It has memory or registers accessible through read/write operation (16 and 8 bits).
 */
class Io16 {
  public:
    // Nested types
    // -- dependencies
    // Interface
    // -- read/write 16/8 bits
    // Constructors
    // Rule of 5
    virtual ~Io16() noexcept = default;
  private:
    // Internalities
};

/**
 * Device tasked with running the bus (request a 16-bits/8-bit read/write operation).
 *
 * The address of operation has to be decoded by the bus.
 */
class Runner16 {
  public:
    // Nested types
    // -- dependencies
    // Interface
    // Constructors
    // Rule of 5
    virtual ~Runner16() noexcept = default;
  private:
    // Internalities
};

/**
 * Device tasked with selecting the Runner16 that will run.
 *
 * Meaningfull when there are more than one runner.
 */
class Arbiter16 {
  public:
    // Nested types
    // -- dependencies
    // Interface
    // Constructors
    // Rule of 5
    virtual ~Arbiter16() noexcept = default;
  private:
    // Internalities
};

/**
 * Device tasked with selecting the Io16 to dispatch the read/write operation.
 */
class AddressDecoder {
  public:
    // Nested types
    // -- dependencies
    // Interface
    // Constructors
    // Rule of 5
    virtual ~AddressDecoder() noexcept = default;
  private:
    // Internalities
};

// using Device16 = std::variant<Runner16, Io16, Arbiter16, AddressDecoder>;

class Bus16 {
  public:
    // Interface
    // -- read/write 8/16bits -> call decoder-> get device16 as concrete read/write 8/16 bits
    // Constructors
    // -- with a collection of std::unique_ptr<Device16>
    /**
     * Create a 16-bits bus with an ordered collection of devices attached to it.
     *
     * Processors and peripherals are collected separately.
     * The first device being an address decoder, as well as the first device being an
     * arbiter, are attributed to these roles.
     *
     * @param devices the list of devices to attach to the bus, the order does matters.
     */
    Bus16(std::vector<Device16*> devices) {
        for (Device16* dev : devices) {
            if (nullptr == arbiter) if (Arbiter16* arb = dynamic_cast<Arbiter16*>(dev)) arbiter = arb;
            if (nullptr == decoder) if (AddressDecoder* dec = dynamic_cast<AddressDecoder*>(dev)) decoder = dec;
            if (Io16* io = dynamic_cast<Io16*>(dev)) ios.push_back(io);
            if (Runner16* runner = dynamic_cast<Runner16*>(dev)) runners.push_back(runner);
        }
    }

    // Rule of 5 (not copyable because of devices)
    // Other methods
    bool hasArbiter() const { return arbiter != nullptr; }
    bool hasDecoder() const { return decoder != nullptr; }
    bool hasRunners() const { return !runners.empty(); }
    bool hasIos() const { return !ios.empty(); }
    bool hasValidDeviceSet() const { return hasIos() && hasRunners() && hasArbiter() && hasDecoder(); }

    bool run(Millisec msec) {
        // arbiter->select(processors)->run(msec.value); // TODO how does the processors have access to this bus ?
    }

  private:
    // Internalities
    /**
     * Register (owning) of all the devices attached to the bus.
     */
    std::vector<Io16*> ios;

    /**
     * Non-owning extraction of processors from devices, in the same order.
     */
    std::vector<Runner16*> runners;

    /**
     * Non-owning bus arbiter.
     */
    Arbiter16* arbiter = nullptr;

    /**
     *Non-owning address decoder;
     */
    AddressDecoder* decoder = nullptr;
};

};  // namespace emul68k
};  // namespace cmspk
// ================[ END movable code ]==================

// ================[ BEGIN common code ]==================
class MockedCpu : public cmspk::emul68k::Runner16, public cmspk::emul68k::Device16 {};
class MockedGateArray : public cmspk::emul68k::Arbiter16, public cmspk::emul68k::AddressDecoder, public cmspk::emul68k::Device16 {};
class MockedRom : public cmspk::emul68k::Io16, public cmspk::emul68k::Device16 {};

// ================[ END common code ]==================

// ================[ BEGIN specs suite ]==================

TEST_CASE("Bus", "[bus]") {
    SECTION("General behaviour") {
        GIVEN("A list of device with a CPU that only reads memory, an address decoder, a bus arbiter and a regular device") {
            MockedGateArray gateArray;
            MockedCpu cpu;
            MockedRom rom;

            WHEN("A bus is created with those devices") {
                cmspk::emul68k::Bus16 bus(std::vector<cmspk::emul68k::Device16*>{(cmspk::emul68k::Device16*)&gateArray, (cmspk::emul68k::Device16*)&cpu,
                                                                                 (cmspk::emul68k::Device16*)&rom});
                THEN("The bus auto-assessment of validity passes") {
                    REQUIRE(bus.hasArbiter());
                    REQUIRE(bus.hasDecoder());
                    REQUIRE(bus.hasRunners());
                    REQUIRE(bus.hasIos());
                    REQUIRE(bus.hasValidDeviceSet());
                }
                THEN("Running the bus for one time step will call the arbiter"){};
                THEN("Running the bus for one time step will call the CPU"){};
                THEN("Running the bus for one time step will call the address decoder"){};
                THEN("Running the bus for one time step will call the regular device"){};
            }
        }
    }
}

// ================[ END specs suite ]==================
