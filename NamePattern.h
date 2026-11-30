#pragma once
// ─────────────────────────────────────────────────────────────────────────────
//  Exclusion name patterns (no MFC — unit-testable on its own).
//
//  A pattern is a regular expression (ECMAScript, case-insensitive) matched
//  against a file / folder name.  To make the everyday cases work as people
//  expect:
//
//  • Wildcards are accepted.  '*' and '?' at the start of the pattern or
//    after a plain character are wildcards:
//        *.tmp → .*.tmp     IMG_* → IMG_.*     file?.txt → file..txt
//    After '.', ')', ']' or an escaped character they stay regex quantifiers:
//        A.*B   (ab)*   [0-9]*   \d+   x{2}?   a+ (plain '+' is always regex)
//
//  • The pattern must match the WHOLE name, or the name WITHOUT its extension.
//    So  A.*B  excludes "AxyB" and "AxyB.txt", but not "xAB" or "ABc.txt".
// ─────────────────────────────────────────────────────────────────────────────
#include <regex>
#include <string>

namespace NamePattern
{

// Wildcards → regex (see above).  Characters inside [...] and escaped
// characters are left alone.
inline std::wstring Normalize(const std::wstring& p)
{
    // What came just before the current character:
    enum Prev { NONE, LITERAL, ATOM, QUANT };
    //  NONE    start, '(', '|', '^', '$'      → '*' / '?' / '+' are wildcards/literals
    //  LITERAL a plain character               → '*' wildcard, '?' wildcard, '+' quantifier
    //  ATOM    '.', ')', ']', escaped char     → '*' '?' '+' are regex quantifiers
    //  QUANT   after * + ? {n}                 → '?' makes it lazy
    Prev prev = NONE;
    std::wstring out;
    bool inClass = false;
    for (size_t i = 0; i < p.size(); ++i)
    {
        wchar_t c = p[i];
        if (inClass)
        {
            out += c;
            if (c == L'\\' && i + 1 < p.size()) out += p[++i];
            else if (c == L']') { inClass = false; prev = ATOM; }
            continue;
        }
        if (c == L'\\' && i + 1 < p.size())          // escaped char: keep both
        {
            out += c; out += p[++i];
            prev = ATOM;
            continue;
        }
        switch (c)
        {
        case L'[':
            inClass = true; out += c;
            break;
        case L'*':
            if (prev == ATOM) { out += c; prev = QUANT; }
            else              { out += L".*"; prev = QUANT; }          // wildcard
            break;
        case L'+':
            if (prev == ATOM || prev == LITERAL) { out += c; prev = QUANT; }
            else                                 { out += L"\\+"; prev = ATOM; }  // literal '+'
            break;
        case L'?':
            if (prev == QUANT || prev == ATOM)   { out += c; prev = NONE; }  // lazy / optional
            else if (!out.empty() && out.back() == L'(') { out += c; prev = NONE; }  // (?: (?=
            else                                 { out += L'.'; prev = ATOM; }       // wildcard
            break;
        case L'{':
            out += c;
            while (i + 1 < p.size() && p[i] != L'}') out += p[++i];  // {n} / {n,m}
            prev = QUANT;
            break;
        case L'(': case L'|':
            out += c; prev = NONE;
            break;
        case L'^':     // anchor only at the start of a pattern / alternative
            if (out.empty() || out.back() == L'(' || out.back() == L'|') { out += c; prev = NONE; }
            else { out += L"\\^"; prev = LITERAL; }
            break;
        case L'$':     // anchor only at the end of a pattern / alternative
            if (i + 1 == p.size() || p[i + 1] == L')' || p[i + 1] == L'|') { out += c; prev = NONE; }
            else { out += L"\\$"; prev = LITERAL; }               // e.g. ~$*.docx
            break;
        case L'.': case L')':
            out += c; prev = ATOM;
            break;
        default:
            out += c; prev = LITERAL;
            break;
        }
    }
    return out;
}

// Compiles a user pattern; returns false if it is still not a valid regex.
inline bool Compile(const std::wstring& pattern, std::wregex& re)
{
    try
    {
        re.assign(Normalize(pattern),
                  std::regex_constants::ECMAScript | std::regex_constants::icase);
        return true;
    }
    catch (const std::regex_error&)
    {
        return false;
    }
}

// Whole name, or the name without its last extension ("a.b.txt" → "a.b").
inline bool Matches(const std::wregex& re, const std::wstring& name)
{
    if (std::regex_match(name, re)) return true;
    size_t dot = name.rfind(L'.');
    if (dot != std::wstring::npos && dot > 0)
        return std::regex_match(name.substr(0, dot), re);
    return false;
}

} // namespace NamePattern
