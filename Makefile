# Run from the repository root. Keep platform-specific flags separate.
ifeq ($(shell uname -s),Darwin)
include Makefile.macos
else
include tools/build/Makefile.portable
endif
