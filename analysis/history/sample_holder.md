# Attempt history: src/sample_holder.cpp

## Notes moved from the source (2027-01-01)

### unit borders

SampleHolder: an original TU of its own (0x40c6f0..0x40c700, initialiser pair 0x40c750).

### SampleHolder::~SampleHolder (0x40c700)

The header's empty-destructor members reproduce the original SEH state 4; the true owner class is still unknown.
