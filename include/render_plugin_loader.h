// Loading of the renderer plugins (render_plugin_loader.cpp).
#ifndef RENDER_PLUGIN_LOADER_H
#define RENDER_PLUGIN_LOADER_H
#include "rallytrophy.h"

typedef List<RenderDevice*>::Node AdapterNode;

// A loaded renderer plugin DLL.
struct Plugin { // 8 bytes
    List<RenderDevice*>* devices; // 0x0: returned by the DLL's BeGetDevices()
    HMODULE module;               // 0x4
};

// Loads the renderer plugins (device/bbdx8.dll, through BeGetDevices) and keeps their devices. 0x28 bytes.
class RenderPluginLoader {
public:
    RenderPluginLoader();                                // 0x4bbdf0
    ~RenderPluginLoader();                               // 0x4bbe20
    int LoadPlugin(const char* dll);         // loads a plugin; returns the device count
    int SelectDevice(RenderDevice* adapter); // selects the adapter
    List<RenderDevice*>* GetDevices();       // all devices
    void UnloadPlugins();                       // unloads the plugins

    List<RenderDevice*> m_devices; // 0x0
    List<Plugin*> m_plugins;       // 0x14
};

#endif
