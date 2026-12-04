#pragma once

namespace aw::csgo::sdk {

// Callers supply a buffer of this size for each token, key and value.
inline constexpr int MapEntityTokenSize = 2048;

const char* MapEntity_ParseToken(const char* text, char* token);
const char* MapEntity_SkipToNextEntity(const char* text, char* token);

class CEntityMapData {
public:
    explicit CEntityMapData(const char* firstKey, int size = -1)
        : start_(firstKey), size_(size), cursor_(firstKey) {}

    const char* CurrentBufferPosition();
    bool GetFirstKey(char* key, char* value);
    bool GetNextKey(char* key, char* value);

private:
    const char* start_;
    int size_; // Stored by the caller. The token routines use NUL termination.
    const char* cursor_;
};

}
