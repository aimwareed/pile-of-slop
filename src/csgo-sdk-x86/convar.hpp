#pragma once
#include <cstddef>
#include <cstdint>

namespace aw::csgo::sdk {
class ConCommandBase {
public:
    const char* GetName() const;
    int SilentGetFlags() const;
    void SilentSetFlags(int value);
    void* vtable;
    ConCommandBase* next;
    int field8;
    const char* name;
    const char* help;
    int flags;
};
class ConCommand : public ConCommandBase {
public:
    void (__cdecl *callback)();
};
class ConVar : public ConCommandBase {
public:
    void SetValue(float number) { valueInterface.vtable->setFloat(&valueInterface, number); }
    void SetValue(int number) { valueInterface.vtable->setInt(&valueInterface, number); }
    void SetValue(const char* text) { valueInterface.vtable->setString(&valueInterface, text); }
    const char* GetDefaultValue() const;
    bool SilentGetBool() const;
    float SilentGetFloat() const;
    int SilentGetInt() const;
    void SilentSetInt(int value);
    const char* SilentGetString() const;
private:
    const ConVar* Root() const;
    struct ValueInterface {
        struct VTable {
            void* slot0;
            void (__thiscall *setInt)(ValueInterface*, int);
            void (__thiscall *setFloat)(ValueInterface*, float);
            void (__thiscall *setString)(ValueInterface*, const char*);
        };
        const VTable* vtable;
    } valueInterface;
    ConVar* parent;
    const char* defaultValue;
    const char* value;
    int stringLength;
    unsigned int floatBits, intBits;
    std::byte fields52[12];
    unsigned int intBitsCopy;
};
class ConCommandBaseRef {
public:
    explicit ConCommandBaseRef(unsigned int hash) : next(s_refs), hash(hash) { s_refs = this; }
    static ConCommandBaseRef* s_refs;
    ConCommandBaseRef* next;
    ConCommandBase* command = nullptr;
    unsigned int hash;
};
class CVar {
public:
    struct Iterator {
        struct VTable {
            void (__thiscall *first)(Iterator*);
            void (__thiscall *next)(Iterator*);
            bool (__thiscall *isValid)(Iterator*);
            ConCommandBase* (__thiscall *get)(Iterator*);
        };
        const VTable* vtable;
    };
    struct VTable {
        void* slots0to44[45];
        Iterator* (__thiscall *factoryInternalIterator)(CVar*);
    };
    const VTable* vtable;
    static CVar* Get();
    static CVar* GetDynamic();
    static CVar* s_ptr;
};
ConVar* GetConVar(unsigned int hash);
ConVar* GetConVarByString(const char* name);
class ConCommandRef : public ConCommandBaseRef { public: using ConCommandBaseRef::ConCommandBaseRef; };
class ConVarRef : public ConCommandBaseRef {
public:
    using ConCommandBaseRef::ConCommandBaseRef;
    ConVar* operator->() const { return static_cast<ConVar*>(command); }
};
}
