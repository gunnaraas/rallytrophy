# Attempt history: src/commandline.cpp

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4bc250: "cmd: %s", "commandline:", "  %s"
