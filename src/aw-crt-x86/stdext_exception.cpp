#include "exception.hpp"

namespace stdext {
class exception {
public:
    explicit exception(const char* text) noexcept : message(text) {}
    virtual ~exception();
    virtual const char* what() const noexcept;
    [[noreturn]] void _Raise() const;
protected:
    virtual void _Doraise() const;
private:
    const char* message;
};

class bad_alloc : public exception {
protected:
    using exception::exception;
    void _Doraise() const override;
};

class bad_array_new_length : public bad_alloc {
public:
    bad_array_new_length() noexcept;
    ~bad_array_new_length() override;
};
}

namespace std {
extern void (__cdecl* _Raise_handler)(const stdext::exception&);
}

namespace stdext {
exception::~exception() = default;
const char* exception::what() const noexcept { return message ? message : "unknown exception"; }
void exception::_Doraise() const {}

[[noreturn]] void exception::_Raise() const {
    if (std::_Raise_handler) std::_Raise_handler(*this);
    _Doraise();
    aw_cxx_exception("invoke_watson");
}

void bad_alloc::_Doraise() const {
    aw_cxx_exception("invoke_watson");
}

bad_array_new_length::bad_array_new_length() noexcept : bad_alloc("bad array new length") {}
bad_array_new_length::~bad_array_new_length() = default;
}

namespace std {
[[noreturn]] void __cdecl _Throw_bad_array_new_length() {
    stdext::bad_array_new_length()._Raise();
}
}
