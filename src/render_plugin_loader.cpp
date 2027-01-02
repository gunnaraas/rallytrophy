// RenderPluginLoader (g_renderPluginLoader): loads the renderer plugin DLLs and keeps their devices.
#include "rallytrophy.h"
#include "render_plugin_loader.h"
#include "fpu_control.h"

typedef List<RenderDevice*>* (*BeGetDevicesFunc)();


// FUNCTION: RALLYTROPHY 0x4aecf0
// SYMBOL: ?AddTail@?$List@PAVRenderDevice@@@@QAEXPAVRenderDevice@@@Z

// FUNCTION: RALLYTROPHY 0x414490
// SYMBOL: ?Remove@?$List@PAVRenderDevice@@@@QAEXPAUNode@1@@Z

// FUNCTION: RALLYTROPHY 0x4bbdf0
RenderPluginLoader::RenderPluginLoader()
{
}

// FUNCTION: RALLYTROPHY 0x4bbe20
RenderPluginLoader::~RenderPluginLoader()
{
    UnloadPlugins();
    m_plugins.DeleteAll();
    m_devices.DeleteAll();
}

// Loads a renderer plugin DLL and adds its devices to the device list.
// FUNCTION: RALLYTROPHY 0x4bbf60
int RenderPluginLoader::LoadPlugin(const char* dll)
{
    HMODULE module = LoadLibraryA(dll);
    SaveFpuControlWord();
    if (!module) {
        return 0;
    }
    BeGetDevicesFunc getDevices = (BeGetDevicesFunc)GetProcAddress(module, "BeGetDevices");
    if (!getDevices) {
        FreeLibrary(module);
        return 0;
    }
    Plugin* plugin = new Plugin;
    List<RenderDevice*>* devices = getDevices();
    plugin->module = module;
    plugin->devices = devices;
    for (AdapterNode* node = devices->m_head; node; node = node->next) {
        m_devices.AddTail(node->data);
    }
    m_plugins.AddTail(plugin);
    return m_devices.m_count;
}

// Keeps only `device` and the plugin that provides it, and drops all other devices and plugins.
// Returns 0 if no loaded plugin provides it.
// FUNCTION: RALLYTROPHY 0x4bbff0
int RenderPluginLoader::SelectDevice(RenderDevice* device)
{
    List<Plugin*>::Node* plugin;
    AdapterNode* entry;
    for (plugin = m_plugins.m_head; plugin; plugin = plugin->next) {
        for (entry = plugin->data->devices->m_head; entry; entry = entry->next) {
            if (entry->data == device) {
                break;
            }
        }
        if (entry) {
            goto found;
        }
    }
    return 0;
found:

    AdapterNode* node = m_devices.m_head;
    while (node) {
        AdapterNode* next = node->next;
        if (node->data != entry->data) {
            m_devices.Remove(node);
        }
        node = next;
    }

    List<Plugin*>::Node* other = m_plugins.m_head;
    while (other) {
        List<Plugin*>::Node* next = other->next;
        if (other != plugin) {
            // Bug in the original: unloads the selected plugin's module, not other's.
            FreeLibrary(plugin->data->module);
            if (other->data) {
                delete other->data;
            }
            m_plugins.Remove(other);
        }
        other = next;
    }
    return 1;
}

// Forgets all devices and unloads every plugin DLL.
// FUNCTION: RALLYTROPHY 0x4bc120
void RenderPluginLoader::UnloadPlugins()
{
    m_devices.RemoveAll();
    List<Plugin*>::Node* node = m_plugins.m_head;
    while (node) {
        List<Plugin*>::Node* next = node->next;
        FreeLibrary(node->data->module);
        if (node->data) {
            delete node->data;
        }
        m_plugins.Remove(node);
        node = next;
    }
}

List<RenderDevice*>* RenderPluginLoader::GetDevices() { return &m_devices; }
