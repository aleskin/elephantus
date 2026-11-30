#pragma once

#include "core/party/flow.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace ce::core
{

// A name for the records table: from 3 to 6 letters (owner, 2026-11-30).
inline constexpr std::size_t min_name_letters = 3;
inline constexpr std::size_t max_name_letters = 6;

// The letters of a name, in the order the picker goes through them.
// TODO(CEL-00079): Russian, Latin and digits until the owner says which.
std::u32string_view name_alphabet();

// UTF-8 for drawing and for the records file.
std::string to_utf8(std::u32string_view text);

// Writing a name like on an old arcade machine. Up/down go through the letters, A or right
// puts the letter into the name, B or left erases the last one. Before the first letter of
// the alphabet there is "OK", once the name has min_name_letters: A on it finishes. After
// max_name_letters only "OK" is left. On the keyboard the name can simply be typed.
class NameEntry
{
public:
    void input(const MenuInput& input);
    // A typed character: a letter of the alphabet (small letters become capital) goes into
    // the name, the rest is ignored.
    void type(char32_t character);
    void erase();
    // Enter on the keyboard: finishes when the name is long enough.
    void finish();

    bool done() const;
    const std::u32string& letters() const;
    std::string name() const;
    // The letter under the cursor; nullopt for "OK".
    std::optional<char32_t> picked() const;

private:
    // "OK" can be chosen: the name has enough letters.
    bool ok_allowed() const;
    void step_pick(int direction);

    std::u32string letters_;
    // 0 is "OK", i is name_alphabet()[i - 1].
    std::size_t pick_ = 1;
    bool done_ = false;
};

} // namespace ce::core
