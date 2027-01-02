// The command line (commandline.cpp).
#ifndef COMMAND_LINE_H
#define COMMAND_LINE_H

// The parsed command line (0x1008 bytes).
class CommandLine {
public:
    CommandLine(const char* commandLine); // 0x4bc210
    ~CommandLine();                       // 0x4bc240
    void Parse(const char* commandLine);  // 0x4bc250
    int GetCount() const { return m_count; }
    const char* GetArg(int index) const { return m_args[index]; }

    int m_count;           // 0x0
    char* m_args[0x400];   // 0x4
    char* m_buffer;        // 0x1004: copy of the command line, split in place
};

extern CommandLine* g_commandLine;  // 0x56b0c4

#endif
