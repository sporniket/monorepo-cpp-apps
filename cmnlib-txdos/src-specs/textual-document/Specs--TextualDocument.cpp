// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 David SPORN
// ---
// This is part of **term library by sporniket**.
// A collection of utilities for writing terminal-hosted applications.
// ---
// @since v0.0.4

// standard libs
#include <expected>
#include <set>
#include <vector>

// testing framework
#include <catch2/catch_test_macros.hpp>

// project

// ================[ BEGIN draft code ]==================
#include "cmspk/txdos/History.hpp"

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
 * A scope defined by two bounding locations.
 */
using LocationScope = basic_left_closed_right_open_range<Location>;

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
    // ---- action model
    enum class ActionType {
        insert_char
        //, delete_char, delete_range, replace_range
        //,...
    };
    struct SingleCharActionArguments {
        Location at;
        char32_t data;
    };
    // TODO StringActionArguments {LocationScope scope; std::unique_ptr<std::u32string> data}
    using InsertCharArguments = SingleCharActionArguments;
    struct Action {
        ActionType type;
        std::variant<InsertCharArguments> args;
    };
    // ---- visitor pattern
    using VisitScope = LocationScope;
    enum class VisitOption {
        force_new_line_at_the_end,
    };
    struct VisitRequest {
        VisitScope scope;
        std::set<VisitOption> options;
    };
    static constexpr VisitScope all_the_text{.begin = start_of_text, .end = end_of_text};
    using rangeOfLines = basic_left_closed_right_open_range<Body::const_iterator>;
    using visitableLines = std::vector<rangeOfLines>;
    using rangeOfCharacters = basic_left_closed_right_open_range<std::u32string::const_iterator>;
    using visitableCharacters = std::vector<rangeOfCharacters>;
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
        ExpectedVoid grantVisit(Visitor& visitor, const VisitRequest& request) const {
            col_index_t from = request.scope.begin.col;
            if (from >= data.size()) {
                visitor.visitChars(request, {{.begin = data.cend(), .end = data.cend()}});
                return ExpectedVoid();
            }

            std::u32string::const_iterator itFrom = data.cbegin() + from;

            col_index_t to = request.scope.end.col;
            if (to <= from) {
                visitor.visitChars(request, {{.begin = itFrom, .end = itFrom}});
                return ExpectedVoid();
            }
            if (to >= data.size()) {
                visitor.visitChars(request, {{.begin = itFrom, .end = data.cend()}});
                return ExpectedVoid();
            }

            visitor.visitChars(request, {{.begin = itFrom, .end = data.cbegin() + to}});
            return ExpectedVoid();
        }

        ExpectedVoid insertChar(uint32_t character, col_index_t at) {
            data.insert(at, 1, character);
            return ExpectedVoid();
        }

        ExpectedVoid deleteChar(col_index_t at) {
            data.erase(at, 1);
            return ExpectedVoid();
        }

      private:
        std::u32string data;
    };  // TODO
    // TODO constructor
    TextualDocument() : body(), charCount(0), cursor(start_of_text) {
        body.reserve(1024);
        body.emplace_back();
    }

    size_t getLineCount() { return body.size(); }
    size_t getCharacterCount() { return charCount; }
    ExpectedVoid grantVisit(Visitor& visitor, const VisitRequest& request) const {
        row_index_t from = request.scope.begin.row;
        if (from >= body.size()) {
            visitor.visitLines(request, {{.begin = body.cend(), .end = body.cend()}});
            return ExpectedVoid();
        }

        Body::const_iterator itFrom = body.cbegin() + from;

        row_index_t to = request.scope.end.row;
        if (to <= from) {
            visitor.visitLines(request, {{.begin = itFrom, .end = itFrom}});
            return ExpectedVoid();
        }
        if (to >= body.size()) {
            visitor.visitLines(request, {{.begin = itFrom, .end = body.cend()}});
            return ExpectedVoid();
        }
        visitor.visitLines(request, {{.begin = itFrom, .end = body.cbegin() + to}});
        return ExpectedVoid();
    }
    ExpectedVoid putChar(uint32_t character) {
        history.record(createInsertCharacterAction(character));
        return history.recall()
        .and_then([this](const Action* action) -> ExpectedVoid {
            return this->applyAction(action);
        });
    }
    bool canUndo() { return history.canGoBack(); }
    ExpectedVoid undo() { return history.goBack().and_then([this](const Action* action) -> ExpectedVoid {
            return this.applyAction(action);
        }); }
    bool canRedo() { return history.canGoForward(); }
    ExpectedVoid redo() { return history.goForward().and_then([this](const Action* action) -> ExpectedVoid {
            return this.revertAction(action);
        }; }

    // ---
  private:
    Body body;
    History<Action> history;
    Location cursor;
    size_t charCount;

    Action createInsertCharacterAction(char32_t c) { return {.type = ActionType::insert_char, .args = SingleCharActionArguments{.at = cursor, .data = c}}; }
    ExpectedVoid applyAction(const Action* action) {
        switch (action->type) {
            case ActionType::insert_char: {
                InsertCharArguments args = std::get<InsertCharArguments>(action->args);
                body.at(args.at.row).insertChar(args.data, args.at.col);
                cursor.row = args.at.row;
                cursor.col = args.at.col+1;
            } break;
            default:
                // do nothing
                break;
        }
            return ExpectedVoid();
    }
    ExpectedVoid revertAction(const Action* action) {
        switch (action->type) {
            case ActionType::insert_char: {
                InsertCharArguments args = std::get<InsertCharArguments>(action->args);
                body.at(args.at.row).deleteChar(args.at.col);
                cursor.row = args.at.row;
                cursor.col = args.at.col;
            } break;
            default:
                // do nothing
                break;
        }
            return ExpectedVoid();
    }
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
    using VisitOption = cmspk::txdos::TextualDocument::VisitOption;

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
                if (currentLine + 1 != rols.end || request.options.contains(VisitOption::force_new_line_at_the_end)) {
                    data.push_back((char32_t)10);
                }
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

// ================[ END draft code ]==================

// ================[ BEGIN common code ]==================

// ================[ END common code ]==================

// ================[ BEGIN specs suite ]==================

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
                    document.grantVisit(tg, {.scope = cmspk::txdos::TextualDocument::all_the_text, .options = {}});
                    REQUIRE(tg.getData().compare(U"A") == 0);
                }
            }
        }
    }
    SECTION("Reading document") {
        GIVEN("A textual document made of a single long line") {
            cmspk::txdos::TextualDocument document;
            for (const char32_t c : std::u32string(U"hello world")) {
                document.putChar(c);
            }
            REQUIRE(document.getLineCount() == 1);
            REQUIRE(document.getCharacterCount() == 11);

            THEN("It can extract a part of the line") {
                TextGrabber tg;
                document.grantVisit(tg, {.scope = {.begin = {.row = 0, .col = 3}, .end = {.row = 1, .col = 8}}, .options = {}});
                REQUIRE(tg.getData().compare(U"lo wo") == 0);
            }
        }
    }
    SECTION("Navigating history") {
        GIVEN("A textual document that got some operation performed") {
            cmspk::txdos::TextualDocument document;
            for (const char32_t c : std::u32string(U"hello world")) {
                document.putChar(c);
            }
            REQUIRE(document.getLineCount() == 1);
            REQUIRE(document.getCharacterCount() == 11);
            REQUIRE(!document.canRedo());
            REQUIRE(document.canUndo());

            THEN("It can undo some operation") {
                for (uint8_t i = 0; i < 6; i++) {
                    document.undo();
                    REQUIRE(document.canRedo());
                    REQUIRE(document.canUndo());
                }
                TextGrabber tg;
                document.grantVisit(tg, {.scope = cmspk::txdos::TextualDocument::all_the_text, .options = {}});
                REQUIRE(tg.getData().compare(U"hello") == 0);

                AND_THEN("It can undo until the document creation") {
                    for (uint8_t i = 0; i < 4; i++) {
                        document.undo();
                        REQUIRE(document.canRedo());
                        REQUIRE(document.canUndo());
                    }
                    document.undo();
                    REQUIRE(document.canRedo());
                    REQUIRE(!document.canUndo());

                    tg.reset();
                    document.grantVisit(tg, {.scope = cmspk::txdos::TextualDocument::all_the_text, .options = {}});
                    REQUIRE(tg.getData().size() == 0);

                    AND_THEN("It can redo all the operationss") {
                        for (uint8_t i = 0; i < 10; i++) {
                            document.redo();
                            REQUIRE(document.canRedo());
                            REQUIRE(document.canUndo());
                        }
                        document.redo();
                        REQUIRE(!document.canRedo());
                        REQUIRE(document.canUndo());

                        tg.reset();
                        document.grantVisit(tg, {.scope = cmspk::txdos::TextualDocument::all_the_text, .options = {}});
                        REQUIRE(tg.getData().compare(U"hello world") == 0);
                    }
                }
            }
        }
    }
}

// ================[ END specs suite ]==================
