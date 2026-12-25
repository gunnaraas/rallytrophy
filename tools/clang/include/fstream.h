#pragma once
#include <iostream.h>
class filebuf {
public:
    static const int openprot;
};
class fstream : public iostream {
public:
    fstream();
    fstream(const char* name, int mode, int protection = filebuf::openprot);
    virtual ~fstream();
    void open(const char* name, int mode, int protection = filebuf::openprot);
    void close();
};
