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
#include "cmspk/txdos/History.hpp"

// ================[ BEGIN draft code ]==================
namespace cmspk {
namespace txdos {

/**
 * Representation of a range, with the "left" bound included, and the "right" bound excluded.
 *
 * @param BoundaryT the type of the bounds.
 */
template <class BoundaryT>
struct basic_left_closed_right_open_range {
    /**
     * "Left" bound, a.k.a. "the beginning" of the range.
     */
    BoundaryT begin;

    /**
     * "Right" bound, a.k.a. "the end" of the range.
     */
    BoundaryT end;
};

/**
 * Type alias for representing a row index.
 *
 * MUST be an unsigned, integer, type. NO requirements on storage width, so DON'T assume a specific storage width.
 */
using row_index_t = size_t;

/**
 * Type alias for representing a column index.
 *
 * MUST be an unsigned, integer, type. NO requirements on storage width, so DON'T assume a specific storage width.
 */
using col_index_t = size_t;

/**
 * Representation of a location inside.
 *
 * A location is absolute and positive, because it uses `size_t` as storage type.
 */
struct Location {
    /**
     * Vertical coordinate, a.k.a. "row".
     * */
    row_index_t row;

    /**
     * Horizontal coordinate, a.k.a. "column", or "col" for short.
     * */
    col_index_t col;
};

/**
 * Builtin predefinition of the location of the start of a text.
 */
static constexpr Location start_of_text{.row = (row_index_t)0, .col = (col_index_t)0};

/**
 * Builtin predefined row index : the highest value.
 */
static constexpr row_index_t max_row = (row_index_t)-1;  // binary trick

/**
 * Builtin predefined column index : the highest value.
 */
static constexpr col_index_t max_col = (col_index_t)-1;  // binary trick

/**
 * Builtin predefinition of the location of the end of a text.
 */
static constexpr Location end_of_text{.row = max_row, .col = max_col};

class TextualDocument {
  public:
    // ==== nested types
    enum class ErrorType { _undefined };
    struct Error {
        ErrorType type;
    };
    using ExpectedVoid = std::expected<void, Error>;
    // ---- Line model
    class Line;  // see below
    using Body = std::vector<Line>;
    // ---- visitor pattern
    using VisitRequest = basic_left_closed_right_open_range<Location>;
    static constexpr VisitRequest all_the_text{.begin = start_of_text, .end = end_of_text};
    using rangeOfLines = basic_left_closed_right_open_range<Body::const_iterator>;
    using visitableLines = std::vector<rangeOfLines>;
    using rangeOfCharacters = basic_left_closed_right_open_range<std::u32string::const_iterator>;
    using visitableCharacters = std::vector<rangeOfCharacters>;
    // ---- constants
    /**
     * Visitor pattern, is given __read__ access to lines and line content.
     */
    class Visitor {
      public:
        virtual void visitLines(const VisitRequest& request, const visitableLines& response) = 0;
        virtual void visitChars(const VisitRequest& request, const visitableCharacters& response) = 0;
        // TODO rule of 5
        virtual ~Visitor() {};
    };
    class Line {
      public:
        void grantVisit(Visitor& visitor, const VisitRequest& request) const {
            // TODO
        }

      private:
        std::u32string data;
    };  // TODO
    // TODO constructor

    size_t getLineCount() { return 0; }
    size_t getCharacterCount() { return 0; }
    ExpectedVoid grantVisit(Visitor& visitor, const VisitRequest& request) const { return ExpectedVoid(); }
    ExpectedVoid putChar(uint32_t character) { return ExpectedVoid(); }
    ExpectedVoid undo() { return ExpectedVoid(); }
    ExpectedVoid redo() { return ExpectedVoid(); }

    // ---
};

};  // namespace txdos
};  // namespace cmspk
// ----- suite
/**
 * Textual document visitor that retrieve a portion of text of the document.
 *
 * To get the full text, request all the lines, all the chars, like this :
 *
 * ```
 * VisitRequest requestAll{.begin={.row=0, .cols=0}, .end={.row=(size_t) -1, .col=(size_t) -1}};
 * ```
 * */
class TextGrabber : public cmspk::txdos::TextualDocument::Visitor {
  private:
    // Type dependencies
    using Body = const cmspk::txdos::TextualDocument::Body;
    using rangeOfLines = const cmspk::txdos::TextualDocument::rangeOfLines;
    using visitableLines = const cmspk::txdos::TextualDocument::visitableLines;
    using rangeOfCharacters = const cmspk::txdos::TextualDocument::rangeOfCharacters;
    using visitableCharacters = const cmspk::txdos::TextualDocument::visitableCharacters;
    using VisitRequest = const cmspk::txdos::TextualDocument::VisitRequest;

    //
    static constexpr char32_t line_feed = (char32_t)10;

  public:
    // TODO -- constructors
    TextGrabber(std::u32string::size_type capacity = (std::u32string::size_type)100) : data(capacity, 0) { data.clear(); }
    // TODO -- rule of five
    // overrides
    void visitLines(const VisitRequest& request, const visitableLines& response) override {
        reset();
        for (const rangeOfLines& rols : response) {
            for (Body::const_iterator currentLine = rols.begin; currentLine != rols.end; currentLine++) {
                currentLine->grantVisit(*this, request);
                data.push_back((char32_t)10);
            }
        }
    };
    void visitChars(const VisitRequest& request, const visitableCharacters& response) override {
        for (const rangeOfCharacters& rocs : response) {
            for (std::u32string::const_iterator currentChar = rocs.begin; currentChar != rocs.end; currentChar++) {
                data.push_back(*currentChar);
            }
        }
    };

    // access
    const std::u32string& getData() const noexcept { return data; }
    void reset() noexcept { data.clear(); }

  private:
    std::u32string data;
};

TEST_CASE("TextualDocument", "[textual_document]") {
    SECTION("Initialisation") {
        GIVEN("A new textual document") {
            cmspk::txdos::TextualDocument document;

            THEN("It has a single, empty line") {
                REQUIRE(document.getLineCount() == 1);
                REQUIRE(document.getCharacterCount() == 0);
            }
        }
    }
    SECTION("Basic editing and reading", "Most of tests will rely on this") {
        GIVEN("A new textual document") {
            cmspk::txdos::TextualDocument document;

            THEN("It can accept characters") {
                // cmspk::txdos::TextualDocument::ExpectedVoid rptch =
                REQUIRE(document.putChar((uint32_t)65));  // uppercase A
                REQUIRE(document.getCharacterCount() == 1);

                AND_THEN("It can give access to its content") {
                    TextGrabber tg;
                    document.grantVisit(tg, cmspk::txdos::TextualDocument::all_the_text);
                    REQUIRE(tg.getData().compare(U"A") == 0);
                }
            }
        }
    }
}

// ================[ END draft code ]==================

// ================[ BEGIN common code ]==================
struct DummyRecord {
    uint8_t value = 0;
};
// ================[ END common code ]==================

// ================[ BEGIN specs suite ]==================

TEST_CASE("History", "[history]") {
    SECTION("Setting up", "How an history instantiation can behave") {
        GIVEN("An history initialized without arguments") {
            cmspk::txdos::History<DummyRecord> history;

            THEN("It is empty") {
                REQUIRE(history.size() == 0);
                REQUIRE(history.empty());
            }
            THEN("It has a default capacity of 100") { REQUIRE(history.capacity() == 100); }
        }
        GIVEN("An history initialized with a non-zero capacity") {
            cmspk::txdos::History<DummyRecord> history(50);

            THEN("It is empty") {
                REQUIRE(history.size() == 0);
                REQUIRE(history.empty());
            }
            THEN("It has the specified capacity") { REQUIRE(history.capacity() == 50); }
        }
        GIVEN("An history initialized with a zero capacity") {
            cmspk::txdos::History<DummyRecord> history(0);

            THEN("It is empty") {
                REQUIRE(history.size() == 0);
                REQUIRE(history.empty());
            }
            THEN("It has a forced capacity of 1") { REQUIRE(history.capacity() == 1); }
        }
    }
    SECTION("Storing and retrieving data") {
        GIVEN("An empty history") {
            cmspk::txdos::History<DummyRecord> history;

            THEN("It can store multiple records") {
                for (uint8_t i = 0; i < 10; i++) {
                    DummyRecord r{.value = i};
                    history.record(r);
                    REQUIRE(history.size() == (size_t)(i + 1));
                }
                AND_THEN("It can retrieves the last one") {
                    std::expected<const DummyRecord*, cmspk::txdos::History<DummyRecord>::Error> result = history.recall();
                    REQUIRE(result);
                    REQUIRE(result.value()->value == (uint8_t)9);
                }
            }
        }
        GIVEN("An history filled to its capacity") {
            cmspk::txdos::History<DummyRecord> history(5);
            for (uint8_t i = 0; i < 5; i++) {
                history.record(DummyRecord{.value = i});
            }
            REQUIRE(history.capacity() == (uint8_t)5);
            REQUIRE(history.size() == history.capacity());
            REQUIRE(history.recall());
            REQUIRE(history.recall().value()->value == (uint8_t)4);

            THEN("Storing a new record does not change its size") {
                history.record(DummyRecord{.value = (uint8_t)5});
                REQUIRE(history.capacity() == (uint8_t)5);
                REQUIRE(history.size() == history.capacity());
                REQUIRE(history.recall());
                REQUIRE(history.recall().value()->value == (uint8_t)5);

                AND_THEN("It has discarded the oldest record") {
                    for (uint8_t i = 0; i < 4; i++) history.goBack();  // return to oldest
                    REQUIRE(history.recall());
                    REQUIRE(history.recall().value()->value == (uint8_t)1);
                    history.goBack();
                    REQUIRE(!history.recall());
                    REQUIRE(history.recall().error().type == cmspk::txdos::History<DummyRecord>::ErrorType::out_of_range);
                }
            }
        }
    }
    SECTION("Navigating history") {
        GIVEN("An history loaded with 10 elements storing values from 0 to 9") {
            cmspk::txdos::History<DummyRecord> history;
            for (uint8_t i = 0; i < 10; i++) {
                DummyRecord r{.value = i};
                history.record(r);
            }

            THEN("It can't go forward") {
                REQUIRE(!history.canGoForward());
                std::expected<void, cmspk::txdos::History<DummyRecord>::Error> resultForward = history.goForward();
                REQUIRE(!resultForward);
                REQUIRE(resultForward.error().type == cmspk::txdos::History<DummyRecord>::ErrorType::out_of_range);
                std::expected<const DummyRecord*, cmspk::txdos::History<DummyRecord>::Error> resultRecallForward = history.recall();
                REQUIRE(resultRecallForward);
                REQUIRE(resultRecallForward.value()->value == (uint8_t)9);
            }

            THEN("It can go back") {
                REQUIRE(history.canGoBack());
                std::expected<void, cmspk::txdos::History<DummyRecord>::Error> resultBack = history.goBack();
                REQUIRE(resultBack);
                std::expected<const DummyRecord*, cmspk::txdos::History<DummyRecord>::Error> resultRecallBack = history.recall();
                REQUIRE(resultRecallBack);
                REQUIRE(resultRecallBack.value()->value == (uint8_t)8);

                AND_THEN("It can't go back further than before the oldest record") {
                    for (uint8_t i = 0; i < 8; i++) {
                        REQUIRE(history.canGoBack());
                        history.goBack();
                    }
                    REQUIRE(history.recall());
                    REQUIRE(history.recall().value()->value == (uint8_t)0);  // the oldest record
                    REQUIRE(history.canGoBack());
                    history.goBack();
                    REQUIRE(!history.recall());
                    REQUIRE(history.recall().error().type == cmspk::txdos::History<DummyRecord>::ErrorType::out_of_range);
                    REQUIRE(!history.canGoBack());
                }

                THEN("It can go forward") {
                    REQUIRE(history.canGoForward());
                    std::expected<void, cmspk::txdos::History<DummyRecord>::Error> resultForward = history.goForward();
                    REQUIRE(resultForward);
                    std::expected<const DummyRecord*, cmspk::txdos::History<DummyRecord>::Error> resultRecallForward = history.recall();
                    REQUIRE(resultRecallForward);
                    REQUIRE(resultRecallForward.value()->value == (uint8_t)9);
                }
            }

            WHEN("The cursor is in the middle of the history content") {
                for (uint8_t i = 0; i < 4; i++) {
                    REQUIRE(history.canGoBack());
                    history.goBack();
                }
                REQUIRE(history.recall());
                REQUIRE(history.recall().value()->value == (uint8_t)5);
                REQUIRE(history.size() == (size_t)10);
            }
        }
    }
}

// ================[ END specs suite ]==================
