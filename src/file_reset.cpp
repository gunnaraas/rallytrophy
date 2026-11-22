// Exact VC6 reset helper kept out of file.cpp so its caller retains the original EH model.
#define RT_FILE_TYPED_LAYOUT
#include "rallytrophy.h"
#undef RT_FILE_TYPED_LAYOUT

#include "file_string.h"

// FUNCTION: RALLYTROPHY 0x4a4e60
// original: FUN_004a4e60
void File::Reset()
{
    m_size = -1;
    m_rawEnd = -1;
    m_rawOffset = 0;
    m_position = 0;
    m_stream = 0;
    EraseFileName(m_name);
    m_encrypted = false;
    m_compressed = false;
    m_textMode = false;
    m_unused68 = 0;
    m_unused6c = 0;
    m_cursor = 0;
    m_windowSize = 0;
}

