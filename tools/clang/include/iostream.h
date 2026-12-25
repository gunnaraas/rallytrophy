// The streams of VC6 before the standard, global classes. With _MT, ios carries a lock (include/rt_fstream.h).
#pragma once
class ios {
public:
    enum open_mode { in = 1, out = 2, ate = 4, app = 8, trunc = 16, nocreate = 32, noreplace = 64, binary = 128 };
    enum seek_dir { beg, cur, end };
    int good() const;
    int bad() const;
    int eof() const;
    int fail() const;
    void clear(int state = 0);
    virtual ~ios();
protected:
    ios();
private:
#ifdef _MT
    char _State[76];
#else
    char _State[48];
#endif
};
class ostream : virtual public ios {
public:
    virtual ~ostream();
    ostream& flush();
    ostream& operator<<(ostream& (__cdecl* manipulator)(ostream&));
    ostream& operator<<(const char* s);
    ostream& operator<<(char c);
    ostream& operator<<(int n);
    ostream& operator<<(unsigned int n);
    ostream& operator<<(double d);
    ostream& write(const char* data, int size);
protected:
    ostream();
    int x_floatused;
};
class istream : virtual public ios {
public:
    virtual ~istream();
    istream& read(char* data, int size);
    istream& seekg(long position);
    istream& seekg(long offset, ios::seek_dir from);
    long tellg();
protected:
    istream();
    int x_gcount, x_skipws;
};
class iostream : public istream, public ostream {
public:
    virtual ~iostream();
protected:
    iostream();
};
ostream& __cdecl endl(ostream& stream);
ostream& __cdecl flush(ostream& stream);
extern ostream cout, cerr;
