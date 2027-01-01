#ifndef CONFIG_TYPE_H
#define CONFIG_TYPE_H
// The value types of a ConfigKey, as Config::Define creates their entries and Config::Load parses them (src/config.cpp).
// The names are ours. It must stay out of rallytrophy.h for the match.
enum ConfigType {
    CONFIG_STRING,  // ConfigStringEntry
    CONFIG_INT,     // ConfigIntEntry
    CONFIG_FLOAT,   // ConfigFloatEntry
    CONFIG_VECTOR2, // ConfigVector2Entry
    CONFIG_VECTOR3, // ConfigVector3Entry
    CONFIG_VECTOR4  // ConfigVector4Entry
};
#endif
