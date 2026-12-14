// Model-part objects and the texture/sprite/loading-screen helpers that share their address range
// (0x4a65c0-0x4a9b00). Data structures: analysis/mesh-triangle-cache.md, analysis/model-name-state.md;
// layouts: include/model_triangle_cache.h, include/texture.h, include/loading_screen.h.
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#define TEXTURE_FULL_LAYOUT
#define RENDER_DEVICE_TEXTURES
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "unk_4acd60.h"
#include "x87_xform.h"

typedef char SpriteSizeCheck[sizeof(Sprite) == 0xd4 ? 1 : -1];
typedef char TextureSizeCheck[sizeof(Texture) == 0x68 ? 1 : -1];

extern char DAT_00579bd8[];            // formatted text of Printf
extern unsigned short DAT_00579fd8[];  // its wide copy
extern unsigned short DAT_0057a7d8[];  // wide copy of Print's text
void FUN_004b7670(unsigned short* dst, const char* src, int len); // 0x4b7670: widen a string

// FUNCTION: RALLYTROPHY 0x4a66a0
// SYMBOL: ??1MeshNode@@QAE@XZ
// Compiler-generated MeshNode destructor (jumps to ~MeshModel); Copy's delete[] passes it to the vector dtor helper.
typedef void Generated_4a66a0();

// FUNCTION: RALLYTROPHY 0x4a8350
// The x-shift loop halves a fresh copy `int w = width`, like `int h` below: the extra variable gives the original's
// regalloc.
// History: analysis/history/model_triangle_cache.md
void Texture::Upload(RenderDevice* device)
{
    if (uploaded & 1)
        return;
    if (flags & 0x10)
        flags |= 7;
    if (flags & 2)
        flags |= 4;
    this->device = device;
    VidDevice* textures = device->textures;
    Load(name.Get());
    VidImage* source = image;
    int flagBits = flags;
    int width = source->width;
    int height = source->height;
    int targetWidth = source->width;
    int targetHeight = source->height;
    if (!(flagBits & 0x400)) {
        if (flagBits & 0x100) {
            if (targetWidth > 16)
                targetWidth = targetWidth >= 64 ? targetWidth >> 2 : targetWidth >> 1;
            if (targetHeight > 16)
                targetHeight = targetHeight >= 64 ? targetHeight >> 2 : targetHeight >> 1;
            if (targetWidth > 256)
                targetWidth = 256;
            if (targetHeight > 256)
                targetHeight = 256;
        } else if (flagBits & 0x200) {
            if (targetWidth > 16)
                targetWidth >>= 1;
            if (targetHeight > 16)
                targetHeight >>= 1;
        }
    }
    if (targetWidth != width || targetHeight != source->height) {
        int xShift = 0;
        int yShift = 0;
        int w = width;
        while (w > targetWidth) {
            w >>= 1;
            xShift++;
        }
        int h = source->height;
        while (h > targetHeight) {
            h >>= 1;
            yShift++;
        }
        ((BitmapOps*)source)->Downsample(xShift, yShift, -1);
    }
    if (mipMode == 1)
        textures->MakeTextureFromImage(this, source, flags, 0);
    else
        textures->MakeTextureFromImageDirect(this, source, flags);
    delete image;
    image = 0;
}

// Mantissa lookup tables for fast reciprocal and reciprocal-square-root approximations. Index = top 12
// mantissa bits (bit 11 selects the exponent parity for the square-root tables).
unsigned int DAT_0056bbc0[4096]; // 1 / x: exponent delta | mantissa
unsigned int DAT_0056fbc0[4096]; // sqrt(x): mantissa only
unsigned int DAT_00573bc0[4096]; // 1 / sqrt(x): exponent delta | mantissa

static inline unsigned int FloatBits(float f) { return *(unsigned int*)&f; }

class FastMathTables {
public:
    FastMathTables();
};

// FUNCTION: RALLYTROPHY 0x4a7dc0
FastMathTables::FastMathTables()
{
    double ln2 = log(2.0);
    for (int i = 0; i < 4096; i++) {
        unsigned int bits = FloatBits((float)pow(2.0, -(log(i * 0.000244140625f + 1.0f) / ln2)));
        DAT_0056bbc0[i] = ((bits - 0x3f800000) & 0x7f800000) | (bits & 0x7fffff);
        float x = (i & 0x7ff) * 0.00048828125f + 1.0f;
        if (!(i & 0x800))
            x += x;
        double e = log(x) / ln2 * 0.5;
        DAT_0056fbc0[i] = FloatBits((float)pow(2.0, e)) & 0x7fffff;
        bits = FloatBits((float)pow(2.0, -e));
        DAT_00573bc0[i] = ((bits - 0x3f800000) & 0x7f800000) | (bits & 0x7fffff);
    }
}

static inline int ClampByte(int value)
{
    int result = value;
    if (value < 0)
        result = 0;
    else if (value > 255)
        result = 255;
    return result;
}

// FUNCTION: RALLYTROPHY 0x4a7b80
// Plain vertex->red/green/blue fields with a result-local ClampByte; read and store in red, green, blue order. Scales
// the vertex colour of every opaque chunk by (r, g, b).
// History: analysis/history/model_triangle_cache.md
void ModelObject::TintVertices(const float* rgb)
{
    int count = meshes.Count();
    for (int i = 0; i < count; i++) {
        MeshNode* mesh = meshes.At(i);
        for (unsigned j = 0; j < mesh->chunks.size(); j++) {
            MeshMaterial* material = mesh->chunks[j]->material;
            if (material && material->transparency > 0.5f)
                continue;
            SceneVertex* vertex = mesh->chunks[j]->vertices;
            for (int k = 0; k < mesh->chunks[j]->count; k++, vertex++) {
                int red = ClampByte(FloatToInt(vertex->red * rgb[0]));
                int green = ClampByte(FloatToInt(vertex->green * rgb[1]));
                int blue = ClampByte(FloatToInt(vertex->blue * rgb[2]));
                vertex->red = red;
                vertex->green = green;
                vertex->blue = blue;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4a6d30
void ModelObject::RebuildTriangleCache()
{
    MeshNode* first = meshes.At(0);
    if (first) {
        delete triangleCache;
        triangleCache = new MeshTriangleCache(first);
    }
}

// FUNCTION: RALLYTROPHY 0x4a7560
void ModelObject::CopyModel(const ModelObject* source)
{
    Assign(source);
    meshes.Copy(&source->meshes);
    if (source->triangleCache)
        RebuildTriangleCache();
}

// FUNCTION: RALLYTROPHY 0x4a65c0
MeshList* MeshList::Copy(const MeshList* source)
{
    MeshNode* old = head;
    while (old) {
        MeshNode* next = old->next;
        delete[] old; // original bug: array delete of nodes that were allocated with plain new
        old = next;
    }
    MeshNode* tail = 0;
    const MeshNode* from = source->head;
    head = 0;
    while (from) {
        MeshNode* node = new MeshNode;
        node->radius = from->radius;
        node->radiusSquared = from->radiusSquared;
        node->MeshModel::operator=(*from);
        node->next = 0;
        if (tail)
            tail->next = node;
        else
            head = node;
        tail = node;
        from = from->next;
    }
    return this;
}

// FUNCTION: RALLYTROPHY 0x4a66b0
MeshList::~MeshList()
{
    MeshNode* node = head;
    while (node) {
        MeshNode* next = node->next;
        delete node;
        node = next;
    }
}

// FUNCTION: RALLYTROPHY 0x4a6790
MeshNode* MeshList::FindByRadius(float radius)
{
    MeshNode* found = head;
    if (!found)
        return found;
    int bits = *(int*)&radius;
    bits = (bits & 0x80000000) ? 0 : bits; // negative radii (sign bit set) search as zero
    while (found->next && *(int*)&found->next->radius < bits)
        found = found->next;
    return found;
}

// FUNCTION: RALLYTROPHY 0x4a6800
MeshNode* MeshList::At(int index)
{
    MeshNode* node = head;
    if (!node)
        return 0;
    int i = 0;
    while (node->next && i < index) {
        node = node->next;
        i++;
    }
    return i == index ? node : 0;
}

// FUNCTION: RALLYTROPHY 0x4a6840
int MeshList::Count()
{
    MeshNode* node = head;
    if (!node)
        return 0;
    int count = 1;
    for (node = node->next; node; node = node->next)
        count++;
    return count;
}

// FUNCTION: RALLYTROPHY 0x4a6890
// SYMBOL: ??0ModelObject@@QAE@XZ
ModelObject::ModelObject()
{
    type = 1;
    triangleCache = 0;
}

// FUNCTION: RALLYTROPHY 0x4a68f0
// SYMBOL: ??_GModelObject@@UAEPAXI@Z
typedef void Generated_4a68f0();

// FUNCTION: RALLYTROPHY 0x4a6cb0
ModelObject::~ModelObject()
{
    delete triangleCache;
}

// FUNCTION: RALLYTROPHY 0x4a6dc0
void ModelObject::UpdateBoundsFromMesh()
{
    MeshNode* mesh = meshes.FindByRadius(0);
    if (mesh) {
        mesh->ComputeBoundsAndSphere();
        boundsA = mesh->bounds;
    }
}

// FUNCTION: RALLYTROPHY 0x4a7920
// Returns 0 when any triangle repeats a vertex index or has a zero-length edge.
// The mesh assignment must sit inside j's initialiser (`j = (mesh = At(i), 0)`) for the back-edge reload order.
// History: analysis/history/model_triangle_cache.md
int ModelObject::CheckTriangles()
{
    int ok = 1;
    int count = meshes.Count();
    for (int i = 0; i < count; i++) {
        MeshNode* mesh;
        // fakematch: fetching the mesh inside j's initialiser gives the original's reload order after the triangle loop
        for (unsigned j = (mesh = meshes.At(i), 0); j < mesh->chunks.size(); j++) {
            const SceneVertex* vertices = mesh->chunks[j]->vertices;
            const unsigned short* index = mesh->chunks[j]->indices;
            for (int t = mesh->chunks[j]->triangleCount; t > 0; t--, index += 3) {
                int a = index[0], b = index[1], c = index[2];
                int good = 1;
                if (a == b || a == c || b == c)
                    good = 0;
                const Vec3& p0 = AsVec3(vertices[a].position);
                const Vec3& p1 = AsVec3(vertices[b].position);
                const Vec3& p2 = AsVec3(vertices[c].position);
                Vec3 edge = p1 - p0;
                if (edge.SquaredLength() == 0)
                    good = 0;
                edge = p2 - p0;
                if (edge.SquaredLength() == 0)
                    good = 0;
                edge = p2 - p1;
                if (edge.SquaredLength() == 0 || !good)
                    ok = 0;
            }
        }
    }
    return ok;
}

// FUNCTION: RALLYTROPHY 0x4a66e0
void MeshList::Insert(const MeshModel* mesh, float radius)
{
    MeshNode* node = new MeshNode;
    node->radiusSquared = radius * radius;
    node->radius = radius;
    node->MeshModel::operator=(*mesh);
    node->next = 0;
    MeshNode* previous = 0;
    MeshNode* following = head;
    while (following && following->radius < radius) {
        previous = following;
        following = following->next;
    }
    if (!previous)
        head = node;
    else
        previous->next = node;
    node->next = following;
}

// x87 control word of the last SaveFpuControlWord() call (set by 0x4a7d30).
unsigned int dat_00577bc4;
unsigned short dat_00577bc0;

// asm-kept: fldcw has no VC6 C/C++ form (_controlfp is a CRT call, not this instruction).
// FUNCTION: RALLYTROPHY 0x4a7d90
// original: FUN_004a7d90 (SetFpuControlWord)
void SetFpuControlWord(unsigned short control)
{
    __asm fldcw control
}

// asm-kept: fstcw/fldcw have no VC6 C/C++ form (_controlfp is a CRT call, not these instructions).
// FUNCTION: RALLYTROPHY 0x4a7da0
// original: FUN_004a7da0 (GetFpuControlWord)
unsigned short GetFpuControlWord()
{
    unsigned short control;
    __asm fstcw control
    if (dat_00577bc4)
        __asm fldcw dat_00577bc0
    return control;
}

// Catmull-Rom spline value between p1 and p2 for the stored powers t, t^2, t^3 of the parameter.
struct SplineCoefficients {
    float Eval(float p0, float p1, float p2, float p3); // 0x4a7f30
    float t, t2, t3;
};

// FUNCTION: RALLYTROPHY 0x4a7f30
float SplineCoefficients::Eval(float p0, float p1, float p2, float p3)
{
    float a = p0 * -0.5f;
    return ((p1 * 1.5f + a) - p2 * 1.5f + p3 * 0.5f) * t3
        + (p0 - p1 * 2.5f + p2 * 2 - p3 * 0.5f) * t2
        + (p2 * 0.5f + a) * t + p1;
}

// FUNCTION: RALLYTROPHY 0x4a7fd0
// SYMBOL: ??0Texture@@QAE@PBD@Z
Texture::Texture(const char* name)
{
    Init(name);
}

// FUNCTION: RALLYTROPHY 0x4a81b0
void Texture::AddRef()
{
    refCount++;
}

// FUNCTION: RALLYTROPHY 0x4a8160
void Texture::Init(const char* fileName)
{
    name.Set(fileName);
    flags = 0;
    uploaded = 0;
    unk50 = 1;
    unk14 = 0;
    unk20 = 0;
    device = 0;
    image = 0;
    locked = 0;
    mipMode = 1;
    alphaBoost = 0;
    alphaImage = 0;
    wantAlpha = 0;
    refCount = 1;
}

// FUNCTION: RALLYTROPHY 0x4a8030
// SYMBOL: ??0Texture@@QAE@PBDHH@Z
Texture::Texture(const char* file, int flags, int deferLoad)
{
    Init(file);
    if (!deferLoad)
        Load(file);
    this->flags = flags;
}

// FUNCTION: RALLYTROPHY 0x4a80c0
Texture::~Texture()
{
    if (device && (uploaded & 1))
        device->textures->Release(this);
    delete alphaImage;
    surface.data = 0;
    surface.palette = 0;
}

// FUNCTION: RALLYTROPHY 0x4a81c0
void Texture::Load(const char* fileName)
{
    if (image)
        return;
    image = new VidImage(fileName);
    int boost = alphaBoost;
    if (boost && image->format >= 5) {
        image->Convert(7);
        unsigned char* row = image->data;
        for (int y = 0; y < image->height; y++) {
            int width = image->width;
            if (width > 0) {
                unsigned char* pixel = row + 3;
                int x = width;
                do {
                    unsigned int alpha = *pixel + boost;
                    if (alpha > 255)
                        alpha = 255;
                    *pixel = (unsigned char)alpha;
                    pixel += 4;
                    x--;
                } while (x);
            }
            row += image->pitch;
        }
    }
    if (wantAlpha)
        CreateAlpha();
}

// FUNCTION: RALLYTROPHY 0x4a82d0
void Texture::CreateAlpha()
{
    if (!alphaImage && image->format >= 5) {
        alphaImage = new VidImage(image, 1);
        alphaImage->Convert(10);
    }
}

// FUNCTION: RALLYTROPHY 0x4a82b0
void Texture::EnableAlpha()
{
    wantAlpha = 1;
    if (image)
        CreateAlpha();
}

// FUNCTION: RALLYTROPHY 0x4a8490
void Texture::SetState(int a, int b, int c)
{
    if (device)
        device->textures->SetState(this, a, b, c);
}

// FUNCTION: RALLYTROPHY 0x4a84c0
VidImage* Texture::Lock()
{
    if (device && (uploaded & 1)) {
        surface.data = 0;
        device->textures->Lock(this, &surface);
        if (surface.data) {
            locked = 1;
            return &surface;
        }
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x4a8500
void Texture::Unlock()
{
    if (locked && device && (uploaded & 1)) {
        device->textures->Unlock(this);
        locked = 0;
        surface.data = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x4a8560
// SYMBOL: ??_GTexture@@UAEPAXI@Z
typedef void Generated_4a8560();

extern double DAT_004e2958;
extern float DAT_00579bd0;
extern float DAT_00579bd4;

// FUNCTION: RALLYTROPHY 0x4a8580
// SYMBOL: ??0Sprite@@QAE@XZ
Sprite::Sprite()
{
    InitDefaults();
}

// FUNCTION: RALLYTROPHY 0x4a85e0
// SYMBOL: ??0Sprite@@QAE@PBD@Z
Sprite::Sprite(const char* text)
{
    name = text;
    InitDefaults();
}

static __forceinline void SetColor(float* c, float r, float g, float b, float a)
{
    c[0] = r;
    c[1] = g;
    c[2] = b;
    c[3] = a;
}

// FUNCTION: RALLYTROPHY 0x4a8710
// Members are written in plain address order (0x18..0x34 are four value/1 pairs); each colour goes through an inline
// four-float setter, which lets VC6 hoist the 1 stores and keep 3 as an immediate.
// History: analysis/history/model_triangle_cache.md
void Sprite::InitDefaults()
{
    texture = 0;
    unk04 = 0;
    unk08 = 0;
    unk10 = 0;
    unk14 = 0;
    unk18 = 2;
    unk1c = 1;
    unk20 = 4;
    unk24 = 1;
    unk28 = 3;
    unk2c = 1;
    unk30 = 3;
    unk34 = 1;
    SetColor(unk40, 1.0f, 1.0f, 1.0f, 1.0f);
    SetColor(unk50, 0.0f, 0.0f, 0.0f, 0.0f);
    SetColor(unk70, 1.0f, 1.0f, 1.0f, 1.0f);
    SetColor(unk60, 0.0f, 0.0f, 0.0f, 0.0f);
    unk38 = 0;
    unk3c = 0;
    unk80 = 0;
    unk84 = -1;
    SetColor(unk88, 0.0f, 0.0f, 0.0f, 0.0f);
    unk98 = 11;
    unk9c = 0;
    unkb4 = 0;
    unka0 = 0;
    unkc4 = 0;
    unkc8 = 0;
    unkcc = 0;
    unkd0 = 0;
    unkc0 = 0;
}

// FUNCTION: RALLYTROPHY 0x4a86d0
Sprite::~Sprite()
{
}

// FUNCTION: RALLYTROPHY 0x4a8bb0
LoadingScreen::~LoadingScreen()
{
    if (count > 0) {
        Sprite* tile = tiles;
        for (int n = count; n > 0; n--) {
            delete tile->texture;
            tile++;
        }
    }
    delete[] tiles;
    delete[] tileStart;
    delete[] tileEnd;
    delete[] tileUvEnd;
}

// FUNCTION: RALLYTROPHY 0x4a8ae0
// Tint goes through the file's SetColor setter first, zero stores before the argument stores,
// screen size read into float locals at the top, both corners written last.
// History: analysis/history/model_triangle_cache.md
LoadingScreen::LoadingScreen(RenderDevice* screen, const char* image, int alphaTextures, int shrinkToDevice)
{
    SetColor(tint, 1.0f, 1.0f, 1.0f, 1.0f);
    device = screen;
    float w = (float)screen->m_width;
    float h = (float)screen->m_height;
    count = 0;
    tiles = 0;
    tileStart = 0;
    tileEnd = 0;
    tileUvEnd = 0;
    this->shrinkToDevice = shrinkToDevice;
    alpha = 1.0f;
    this->alphaTextures = alphaTextures;
    scale = 1.0f;
    corner[0].x = -0.5f;
    corner[0].y = -0.5f;
    corner[1].x = w - 0.5f;
    corner[1].y = h - 0.5f;
    if (image)
        Load(image);
}

// FUNCTION: RALLYTROPHY 0x4a8cc0
// Splits the image into a grid of device-sized textures: one tile Sprite plus start/end/uv fractions per tile.
// No imageWidth/imageHeight locals; cursors advance by the clamped sizes; sprite fields written as
// tiles[index].field.
// History: analysis/history/model_triangle_cache.md
void LoadingScreen::Load(const char* imageName)
{
    VidImage* image = new VidImage(imageName);
    if (shrinkToDevice) {
        int maxWidth = device->m_width;
        int width = image->width;
        int maxHeight = device->m_height;
        int height = image->height;
        if (width > maxWidth)
            width = maxWidth;
        if (height > maxHeight)
            height = maxHeight;
        ((BitmapOps*)image)->Resize(width, height, -1);
    }
    VidDevice* textures = device->textures;
    int tileWidth = image->width;
    int tileHeight = image->height;
    textures->FitSize(&tileWidth, &tileHeight, 1);
    int columns = image->width / tileWidth + (image->width % tileWidth != 0);
    int rows = image->height / tileHeight + (image->height % tileHeight != 0);
    int total = columns * rows;
    tiles = new Sprite[total];
    tileStart = new Vec2[total];
    tileEnd = new Vec2[total];
    tileUvEnd = new Vec2[total];
    int textureFlags = 0x41;
    if (alphaTextures)
        textureFlags = 0x841;
    int index = 0;
    for (int y = 0; y < image->height;) {
        int x = 0;
        int rowHeight = image->height - y;
        if (rowHeight > tileHeight)
            rowHeight = tileHeight;
        for (; x < image->width; index++) {
            int columnWidth = image->width - x;
            if (columnWidth > tileWidth)
                columnWidth = tileWidth;
            int textureWidth = columnWidth;
            int textureHeight = rowHeight;
            textures->FitSize(&textureWidth, &textureHeight, 0);
            VidImage* tile = new VidImage(textureWidth, textureHeight, image->format);
            tile->Clear();
            ((BitmapOps*)tile)->Blit(image, 0, 0, x, y, columnWidth, rowHeight);
            Texture* texture = new Texture(imageName);
            tiles[index].texture = textures->MakeTextureFromImage(texture, tile, textureFlags, 0);
            tiles[index].unk9c = 14;
            tiles[index].unk98 = 13;
            SetColor(tiles[index].unk60, 1.0f, 1.0f, 1.0f, 1.0f);
            SetColor(tiles[index].unk40, 1.0f, 1.0f, 1.0f, 1.0f);
            SetColor(tiles[index].unk70, 0.0f, 0.0f, 0.0f, 0.0f);
            tiles[index].unk24 = 4;
            tileUvEnd[index].x = (float)(columnWidth - 1) / (float)(tile->width - 1);
            tileUvEnd[index].y = (float)(rowHeight - 1) / (float)(tile->height - 1);
            tileStart[index].x = (float)x / (float)image->width;
            tileStart[index].y = (float)y / (float)image->height;
            tileEnd[index].x = (float)(x + columnWidth) / (float)image->width;
            tileEnd[index].y = (float)(y + rowHeight) / (float)image->height;
            delete tile;
            x += columnWidth;
        }
        y += rowHeight;
    }
    count = total;
    delete image;
}

// FUNCTION: RALLYTROPHY 0x4a9280
void LoadingScreen::SetBlend(int source, int dest)
{
    for (int i = 0; i < count; i++) {
        tiles[i].unk18 = source;
        tiles[i].unk1c = dest;
        if (dest != 1)
            tiles[i].unk24 = 4;
    }
}
// FUNCTION: RALLYTROPHY 0x4a92c0
void LoadingScreen::Draw(RenderDevice* screen, int unused)
{
    SpriteQuad quad;
    quad.color = 0xffffffff;
    quad.uv[0].x = 0;
    quad.uv[0].y = 0;
    quad.uv[1].x = 1.0f;
    quad.uv[1].y = 1.0f;
    quad.scale = scale;
    int a = FloatToInt(alpha * 255.5f);
    if (a < 0)
        a = 0;
    else if (a > 255)
        a = 255;
    ((unsigned char*)&quad.color)[3] = (unsigned char)a;
    float width = corner[1].x - corner[0].x;
    float height = corner[1].y - corner[0].y;
    for (int i = 0; i < count; i++) {
        screen->vf35(&tiles[i]);
        quad.position[0].x = width * tileStart[i].x + corner[0].x;
        quad.position[0].y = height * tileStart[i].y + corner[0].y;
        quad.position[1].x = width * tileEnd[i].x + corner[0].x;
        quad.position[1].y = height * tileEnd[i].y + corner[0].y;
        quad.uv[1].x = tileUvEnd[i].x;
        quad.uv[1].y = tileUvEnd[i].y;
        screen->vf68(&quad);
    }
}

// FUNCTION: RALLYTROPHY 0x4a94c0
// SYMBOL: ??1SpriteQuad@@QAE@XZ
// Compiler-generated SpriteQuad destructor (vector destructors of both vertex arrays), called by Draw's EH unwind.
typedef void Generated_4a94c0();


// FUNCTION: RALLYTROPHY 0x4a9520
// The two EH states before the Sprite unwinds come from the GlyphColor (0x120) and GlyphTail (0x148) members
// with empty inline destructors (original calls the shared empty dtor 0x402c90).
WrappedGlyphFont::WrappedGlyphFont(RenderDevice* device, const char* fontName, float sx, float sy)
{
    texture = 0;
    color = 0xffffffff;
    Load(fontName);
    CreateTexture(device, texture);
    VidImage* image = texture;
    wrapping = 0;
    scaleX = sx;
    scaleY = sy;
    delete image;
    texture = 0;
}

// FUNCTION: RALLYTROPHY 0x4a95d0
WrappedGlyphFont::~WrappedGlyphFont()
{
    delete map;
    delete glyphs;
    delete ids;
    delete sprite.texture;
    delete texture;
}

// FUNCTION: RALLYTROPHY 0x4a9660
// History: sprite.unk9c |= 2 differed (original loads unk9c before the zero stores); a local read right after
// the texture store matches.
// Uploads the font image as the glyph atlas texture and sets up the atlas material.
void WrappedGlyphFont::CreateTexture(RenderDevice* device, VidImage* image)
{
    VidDevice* textures = device->textures;
    sprite.texture = textures->MakeTextureFromImage(new Texture("font"), image, 0x840, 0);
    int unk9c = sprite.unk9c;
    sprite.unk60[0] = 0;
    sprite.unk60[1] = 0;
    sprite.unk60[2] = 0;
    sprite.unk60[3] = 0;
    sprite.unk70[0] = 0;
    sprite.unk70[1] = 0;
    sprite.unk70[2] = 0;
    sprite.unk70[3] = 0;
    sprite.unk14 = 0;
    sprite.unk10 = 0;
    sprite.unk98 = 13;
    sprite.unk18 = 5;
    sprite.unk1c = 6;
    sprite.unk9c = unk9c | 2;
    sprite.unk24 = 4;
}

// FUNCTION: RALLYTROPHY 0x4a97a0
void WrappedGlyphFont::Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy)
{
    FUN_004b7670(DAT_0057a7d8, text, -1);
    PrintWide(device, x, y, DAT_0057a7d8, flags, sx, sy);
}

// FUNCTION: RALLYTROPHY 0x4a9740
void WrappedGlyphFont::Printf(RenderDevice* device, float x, float y, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    vsprintf(DAT_00579bd8, format, args);
    FUN_004b7670(DAT_00579fd8, DAT_00579bd8, -1);
    PrintWide(device, x, y, DAT_00579fd8, 0, 1.0f, 1.0f);
}

// NONMATCHING: RALLYTROPHY 0x4a97f0
// Readable port: draws the wide string glyph by glyph through the device (one vf68 call per glyph), keeping the
// unscaled pen position on the x87 stack. Control flow, calls and every float expression follow the original;
// register allocation and the exact x87 spill layout differ.
// 2026-12-06 (rung 10, ~75 compiles): 769 -> 776 bytes (orig 782), 547 -> ~400 differing bytes, 3 insns left. Evidence: the original
// stores x (pen) and y (baseY) to their homes BEFORE the vf35 call, penX/penY live in the Measure result's slots
// (size.x/size.y updated in place), `pen` is an x87 register variable (needs the named `left = pen + bearing` held
// across vf68, then `pen = left + advance`), advance is (float)b + spacing + w (fild/fiadd), and the quad stores go
// pos0.x, pos1.x, pos0.y, pos1.y. Measure now returns Vec2 (hidden return slot gives the extra EH state).
// Remaining: the original keeps `fmul 0.5` inside both y arms (join starts at `test ebp`), ours cross-jumps the fmul;
// tried per-arm /2, 0.5f, casts, double/float temps, ternary, loop-guard forms (none keeps both fmuls).
// 2026-12-08 (rung 3, ~30 compiles): the missing 6 bytes are that fmul 0.5 (original: A arm fmul; jmp to `test ebp`, B arm
// fmul; test; fsubp). No gain from: swapped if/else arms, separate x/y ifs (780 bytes, regs change), ternary on the whole
// or the subtrahend, shared `half` local (393), CenterOrigin forceinline helper / ternary subtrahend (782 bytes but 465
// differing, ebx/ebp swap), 0.5* operand order, count<=0 guard, while/countdown loops, cached lw/lh locals.
// 2026-12-09 (rung 2, ~65 compiles): 776 -> 782 bytes (= original), insdiff --norm 3 -> 0 lines, 9 differing bytes left.
// Levers: the extra parentheses in `size.y = y - ((size.y - size.y / sy) * 0.5)` stop VC6 cross-jumping the fmul 0.5 of the
// two arms (the arm's own fmul stays before the jmp, as in the original); `(glyph->w * scaleX) * sx` gives the original
// fmul order. Left: only frame slots, the original keeps pen in the dead `text` parameter slot (0x5c) and baseY in the local
// at 0xc, ours has them swapped (and `left` in its own slot). No change from: declaration order and placement of
// pen/baseY (top, before wcslen, before vf35, after quad, after Measure), y->baseY / x->pen in the size init, extra baseY
// references, left at function/loop scope, `pen += bearing` in place (768 bytes, 345 differing), ternary y (second flags
// test, ebx/ebp map shifts), comma-ternary, per-arm /2.0 /2 0.5f (1.0/2) (double) casts, float/double temps.
// 2026-12-09 (rung 1, ~95 compiles, /FAs slot names): ours has baseY=text slot, pen fresh, left=flags; VC6 defers the
// x87-register pen's home (pen gets the text slot only when baseY is gone, pen is volatile, or pen is not enregistered).
// No slot change from: pen refs in size init/newline, extra left/bearing refs, register/volatile, block scopes, if/else
// vs continue vs switch, inline float& AddTo, pen = left copy, one reused temp for bearing/advance/line/space advance.
// 2026-12-09 (rung 1 slot pass, ~75 compiles): target slots are bearing/advance=y, left=text, baseY=new, pen=text (shared with
// left). Memory locals pack by weighted count (needs bearing > left > baseY; ours baseY > bearing > left), then the x87 pen.
// Probes that reach the target slots but change code: baseY stored before wcslen (29 bytes) or before the wrapping test;
// extra real refs ranking bearing > left > baseY (+8 bearing, +4 left; +1/+4 gives left > bearing and left takes y).
// No change: self-assignments, t/u reused temps (x87-only roles add no rank), `w == 0` continue, `count != 0` /
// wrapping-else bodies, one-line pen/baseY decl, line temp removed, address-taken baseY.
// 2026-12-09 (rung 5, ~230 compiles): permute.py (2 seeds, 26 rounds), reorder.py (10 rounds), declorder.py (no asm groups) and 6 own variants
// (pointer/do-while loops, pen as x reference, left folded into pen, bearing+pen operand order, pen/baseY decl order): best stays 9 differing bytes at 782.
// 2026-12-09 (rung 6, 93 compiles): not a symbol-table reactor: 0..30 unused typedefs at the file top, after the last include, and 0..30
// dummy static functions right before PrintWide all leave 9 differing bytes at 782 (other 52 functions stay exact).
// 2026-12-13 (iteration 129, rung 3b, ~45 compiles): still 782 bytes, 9 differing (slots only). No change from: pen/baseY in a file-local
// struct (all three forms; both moved = 86 bytes), baseY declared after vf35, pen assigned late, y/baseY merged in place (774, 510), p/text pointer
// loops (784-799), swapped left/advance operand order, double left/bearing, pen=left;pen+=advance (95), left+=bearing (15), dummy bearing=bearing.
// 2026-12-13 (iteration 130, slot study, ~30 compiles / ~350 probe functions, see NOTES "stack slots" study): counts are post-CSE, pre-tail-merge, flat
// (loop/if weight 1, `+=` = 2): baseY 4, bearing 3, advance 3, left 2, x87 pen = 3 home refs packed last. Target slots need left +2 and bearing +1
// (measured exact slots); only cross-jumped duplicates add refs code-neutrally and none fits here. No change: left/bearing reused for x87-only line/space
// advance (byte-identical, no rank), volatile baseY/left/bearing, baseY as float[1]/struct, baseY declared before wcslen, phantom (void)/copy/CSE refs.
// 2026-12-13 (iteration 142, rung 3b, ~10 compiles): still 782 bytes, 9 differing (slots only). No change: continue instead of `if (w != 0)`, split
// clamp `if (index<0) ..; else if (index>=mapCount) ..`, size.x = size.x + .., (float)glyph->a, advance + left. w>0 / w<0 duplicated body: 968 bytes (767 differing).
void WrappedGlyphFont::PrintWide(RenderDevice* device, float x, float y, const unsigned short* text, int flags,
                                 float sx, float sy)
{
    if (wrapping) {
        PrintWrapped(device, x, y, text, flags, sx, sy);
        return;
    }
    int count = wcslen((const wchar_t*)text);
    if (count == 0)
        return;
    float pen = x; // unscaled x position of the next glyph, reported through DAT_00579bd0
    float baseY = y;
    device->vf35(&sprite);
    SpriteQuad quad;
    quad.color = color;
    quad.scale = 1.0f;
    Vec2 size = Measure(text, sx, sy); // the text size, then reused as the pen position (same slots as the original)
    if (!(flags & 1)) {
        size.x = x - (size.x - size.x / sx) * 0.5;
        size.y = y - ((size.y - size.y / sy) * 0.5);
    } else {
        size.x = x - size.x * 0.5;
        size.y = y - size.y * 0.5;
    }
    for (int i = 0; i < count; i++) {
        unsigned short c = text[i];
        if (c == 32) {
            float advance = spaceW * scaleX;
            pen += advance;
            size.x += advance * sx;
        } else if (c == 10) {
            pen = x;
            size.x = x;
            float line = lineH * scaleY;
            baseY += line;
            size.y += line * sy;
        } else {
            int index = c - firstChar;
            if (index < 0 || index >= mapCount)
                index = 5;
            FontGlyph* glyph = &glyphs[map[index]];
            if (glyph->w != 0) {
                float bearing = glyph->a * scaleX;
                float left = pen + bearing;
                size.x += bearing * sx;
                quad.position[0].x = size.x;
                quad.position[1].x = (glyph->w * scaleX) * sx + size.x;
                quad.position[0].y = size.y;
                quad.position[1].y = lineH * scaleY * sy + size.y;
                quad.uv[0].x = glyph->u0;
                quad.uv[0].y = glyph->v0;
                quad.uv[1].x = glyph->u1;
                quad.uv[1].y = glyph->v1;
                device->vf68(&quad);
                float advance = ((float)glyph->b + spacing + glyph->w) * scaleX;
                pen = left + advance;
                size.x += advance * sx;
            }
        }
    }
    DAT_00579bd0 = pen;
    DAT_00579bd4 = baseY;
}

// FUNCTION: RALLYTROPHY 0x4a87f0
void Sprite::Assign(const Sprite* other)
{
    texture = other->texture;
    unk04 = other->unk04;
    unk08 = other->unk08;
    unk0c = other->unk0c;
    unk10 = other->unk10;
    unk14 = other->unk14;
    unk18 = other->unk18;
    unk1c = other->unk1c;
    unk20 = other->unk20;
    unk24 = other->unk24;
    unk28 = other->unk28;
    unk2c = other->unk2c;
    unk30 = other->unk30;
    unk34 = other->unk34;
    unk38 = other->unk38;
    unk3c = other->unk3c;
    unk40 = other->unk40;
    unk50 = other->unk50;
    unk60 = other->unk60;
    unk70 = other->unk70;
    unk84 = other->unk84;
    unk88 = other->unk88;
    unk98 = other->unk98;
    unk9c = other->unk9c;
    unka0 = other->unka0;
    name = other->name;
    unkb4 = other->unkb4;
    unkb8 = other->unkb8;
    unkbc = other->unkbc;
    unkc4 = 0;
    unkc8 = 0;
    unkcc = 0;
    unkd0 = 0;
    unkc0 = 0;
}

// FUNCTION: RALLYTROPHY 0x4a6910
// SYMBOL: ??0ModelObject@@QAE@PBV0@@Z
ModelObject::ModelObject(const ModelObject* source)
{
    type = 1;
    triangleCache = 0;
    CopyModel(source);
    name = source->name;
}

static __forceinline void PushBack(MeshChunkVec* v, MeshChunk* const& x) { v->Ins(v->end(), 1, x); }

// FUNCTION: RALLYTROPHY 0x4a6ac0
// SYMBOL: ??0ModelObject@@QAE@PAV0@PBUMeshMaterial@@M@Z
// Glow object: a copy of the source's first mesh in which the chunk drawn with `material` is pushed out along its
// normals.
// The append is an inline push_back; the loop counter is a signed int stepped `u++, vertex++` in the for header.
// History: analysis/history/model_triangle_cache.md
ModelObject::ModelObject(ModelObject* source, const MeshMaterial* material, float size)
{
    type = 1;
    triangleCache = 0;
    MeshNode* first = source->meshes.At(0);
    MeshChunk* found = 0;
    int i;
    for (i = 0; i < first->chunks.size(); i++) {
        if (first->chunks[i]->material == material) {
            found = first->chunks[i];
            break;
        }
    }
    MeshModel* glow = new MeshModel;
    MeshChunk* chunk = new MeshChunk(*found);
    SceneVertex* vertex = chunk->vertices;
    for (int u = 0; u < chunk->count; u++, vertex++)
        vertex->position += vertex->normal * size;
    PushBack(&glow->chunks, chunk);
    glow->ComputeBoundsAndSphere();
    meshes.Insert(glow, 0);
    boundsA = glow->bounds;
    delete glow;
}

// FUNCTION: RALLYTROPHY 0x4a73d0
// Keep FindByRadiusSquared defined at the end of the file: only then does VC6 /GX emit the EH frame (two block-local
// ScenePoints). Keep begin() before end() and the lightState store before the transformOwner store. Draws the mesh
// whose radius band contains the camera distance (squared), through the device.
// History: analysis/history/model_triangle_cache.md
void ModelObject::Draw(RenderDevice* device, Camera* camera)
{
    int baked = flags & 4;
    MeshNode* mesh;
    void* owner;
    if (baked) {
        device->vf44(1);
        ScenePoint offset = boundsA.c - (const ScenePoint&)camera->eyePosition;
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = 0;
    } else {
        device->vf46(world.m, 1);
        ScenePoint offset = world.translation() - (const ScenePoint&)camera->eyePosition;
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = this;
    }
    int lightState = GetLightState();
    if (mesh) {
        std::vector<MeshChunk*>::iterator it = mesh->chunks.begin();
        std::vector<MeshChunk*>::iterator end = mesh->chunks.end();
        for (; it != end; ++it) {
            MeshChunk* chunk = *it;
            MeshMaterial* material = chunk->material;
            chunk->lightState = lightState;
            chunk->transformOwner = owner;
            if (chunk->resource && chunk->resource->version != device->resourceVersion)
                chunk->resource->Reload();
            // MeshMaterial is the Sprite of unk_481390.h; chunks are the renderer's mesh objects
            if (material->kind1c == 1 && material->kind18 == 2) {
                device->vf35((Sprite*)material);
                device->vf64((Mesh*)chunk);
            } else {
                device->DrawMesh((DynamicMesh*)chunk, 1);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4a67d0
// Defined after ModelObject::Draw on purpose: see the 0x4a73d0 note (nothrow deduction removes Draw's EH frame).
MeshNode* MeshList::FindByRadiusSquared(float radiusSquared)
{
    MeshNode* found = head;
    if (!found)
        return found;
    int bits = *(int*)&radiusSquared;
    while (found->next && *(int*)&found->next->radiusSquared < bits)
        found = found->next;
    return found;
}

// FUNCTION: RALLYTROPHY 0x4a75a0
// Bakes the object's local transform into its meshes (or clears the baked flag).
// X87XformT (inline asm, forced ebp frame) writes into ONE shared ScenePoint temp; keep this function declared
// last in the file.
// History: analysis/history/model_triangle_cache.md
void ModelObject::SetBaked(int baked)
{
    if (baked) {
        flags |= 4;
        int i;
        int count = meshes.Count();
        for (i = 0; i < count; i++) {
            MeshNode* mesh = meshes.At(i);
            mesh->Transform(local.m);
            mesh->Translate(&position.x);
            mesh->TransformNormals(local.m);
        }
        if (!(boundsA.flags & 3)) {
            Slot2();
        } else {
            ScenePoint center;
            X87XformT(&center.x, &boundsA.c.x, local.m, &position.x);
            boundsA.c = center;
            boundsA.a = boundsA.c;
            boundsA.b = boundsA.c;
            int count2 = meshes.Count();
            for (i = 0; i < count2; i++) {
                MeshNode* mesh = meshes.At(i);
                mesh->ComputeBounds();
                X87XformT(&center.x, &mesh->bounds.c.x, local.m, &position.x);
                mesh->bounds.c = center;
                if (mesh->bounds.a.x < boundsA.a.x)
                    boundsA.a.x = mesh->bounds.a.x;
                if (mesh->bounds.b.x > boundsA.b.x)
                    boundsA.b.x = mesh->bounds.b.x;
                if (mesh->bounds.a.y < boundsA.a.y)
                    boundsA.a.y = mesh->bounds.a.y;
                if (mesh->bounds.b.y > boundsA.b.y)
                    boundsA.b.y = mesh->bounds.b.y;
                if (mesh->bounds.a.z < boundsA.a.z)
                    boundsA.a.z = mesh->bounds.a.z;
                if (mesh->bounds.b.z > boundsA.b.z)
                    boundsA.b.z = mesh->bounds.b.z;
            }
        }
        position.x = position.y = position.z = 0;
        local.Identity();
        world.Identity();
    } else {
        flags &= ~4;
    }
}
