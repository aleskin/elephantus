#include "core/party/name_entry.hpp"

namespace ce::core
{

namespace
{

constexpr std::u32string_view alphabet =
    U"АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

char32_t capital(char32_t character)
{
    if (character >= U'a' && character <= U'z')
    {
        return character - U'a' + U'A';
    }
    if (character >= U'а' && character <= U'я')
    {
        return character - U'а' + U'А';
    }
    if (character == U'ё')
    {
        return U'Ё';
    }
    return character;
}

} // namespace

std::u32string_view name_alphabet()
{
    return alphabet;
}

std::string to_utf8(std::u32string_view text)
{
    std::string out;
    for (const char32_t c : text)
    {
        if (c < 0x80)
        {
            out += static_cast<char>(c);
        }
        else if (c < 0x800)
        {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
        else if (c < 0x10000)
        {
            out += static_cast<char>(0xE0 | (c >> 12));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
        else
        {
            out += static_cast<char>(0xF0 | (c >> 18));
            out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return out;
}

bool NameEntry::ok_allowed() const
{
    return letters_.size() >= min_name_letters;
}

void NameEntry::step_pick(int direction)
{
    const std::size_t first = ok_allowed() ? 0 : 1;
    const std::size_t count = alphabet.size() + 1 - first;
    std::size_t position = pick_ - first;
    position = direction > 0 ? (position + 1) % count : (position + count - 1) % count;
    pick_ = position + first;
}

void NameEntry::input(const MenuInput& input)
{
    if (done_)
    {
        return;
    }
    if (input.confirm || input.right)
    {
        if (pick_ == 0)
        {
            done_ = true;
            return;
        }
        letters_ += alphabet[pick_ - 1];
        if (letters_.size() == max_name_letters)
        {
            pick_ = 0;
        }
        return;
    }
    if (input.back || input.left)
    {
        erase();
        return;
    }
    if (letters_.size() == max_name_letters)
    {
        return;
    }
    if (input.up)
    {
        step_pick(1);
    }
    else if (input.down)
    {
        step_pick(-1);
    }
}

void NameEntry::type(char32_t character)
{
    if (done_ || letters_.size() == max_name_letters)
    {
        return;
    }
    const std::size_t index = alphabet.find(capital(character));
    if (index == std::u32string_view::npos)
    {
        return;
    }
    letters_ += alphabet[index];
    pick_ = ok_allowed() ? 0 : index + 1;
}

void NameEntry::erase()
{
    if (done_ || letters_.empty())
    {
        return;
    }
    letters_.pop_back();
    if (pick_ == 0 && !ok_allowed())
    {
        pick_ = 1;
    }
}

void NameEntry::finish()
{
    if (ok_allowed())
    {
        done_ = true;
    }
}

bool NameEntry::done() const
{
    return done_;
}

const std::u32string& NameEntry::letters() const
{
    return letters_;
}

std::string NameEntry::name() const
{
    return to_utf8(letters_);
}

std::optional<char32_t> NameEntry::picked() const
{
    if (pick_ == 0)
    {
        return std::nullopt;
    }
    return alphabet[pick_ - 1];
}

} // namespace ce::core
