#pragma once

namespace aw {

// The DLL provides storage before its runtime initialization sequence starts.
template<class T> class NoConstruct {
public:
    T value;
};

} // namespace aw
