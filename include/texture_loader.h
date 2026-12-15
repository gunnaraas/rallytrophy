/* The texture loader the Stage hands to its sky and weather effects (member at Stage+0xd4; 0x4aef30 loads a file with
 * load flags). One definition for include/unk_4758b0.h (Sky) and include/unk_474c50.h (SnowFall, RainEffect); include
 * after rallytrophy.h (Texture). */
#ifndef TEXTURE_LOADER_H
#define TEXTURE_LOADER_H

class TextureLoader {
public:
    Texture* Load(const char* name, int flags); // 0x4aef30
};

#endif
