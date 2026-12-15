// The empty string std::string::c_str() hands out for an unallocated string: std::basic_string::_Nullstr()'s
// function-local static (original 0x4e1344), a different object from the pooled literal "" (0x5070b0, e.g. the
// one std::exception("") stores). Hand-written string views that mirror std::string::c_str() return this.
// Iteration 188: replaces `ptr ? ptr : ""` so the two objects keep two symbols.
#ifndef NULLSTR_H
#define NULLSTR_H
struct NullStr {
    static const char* Get() { static const char c = 0; return &c; }
};
#endif
