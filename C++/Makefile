# GNU Make fallback for Linux. Use CMake for Windows or SFML playback.
CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
SECURITY ?= 0
OUT := build-make-$(SECURITY)
CPPFLAGS += -Iinclude -DTITAN_ENABLE_SECURITY=$(SECURITY)
SOURCES := $(wildcard src/Core/*.cpp src/Math/*.cpp src/Interop/*.cpp src/System/*.cpp src/Platform/Linux/*.cpp) src/AI/Text.cpp
ifeq ($(SECURITY),1)
SOURCES += src/Security/Encryption.cpp
LDLIBS += -lcrypto
endif
OBJECTS := $(patsubst %.cpp,$(OUT)/%.o,$(SOURCES))
LIB := $(OUT)/libtitan.a
TESTS := Core Math AI System Interop
ifeq ($(SECURITY),1)
TESTS += Security
endif
BINS := $(addprefix $(OUT)/test_,$(TESTS))

.PHONY: all test example clean
all: $(LIB)
$(LIB): $(OBJECTS)
	$(AR) rcs $@ $^
$(OUT)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -pthread -MMD -MP -c $< -o $@
$(OUT)/test_%: tests/%/Test.cpp $(LIB) tests/Check.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -pthread $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@
test: $(BINS)
	@set -e; for t in $(BINS); do "$$t"; echo "PASS $$t"; done
example: $(LIB)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -pthread examples/CoreExample.cpp $(LIB) $(LDFLAGS) $(LDLIBS) -o $(OUT)/titan_example
	$(OUT)/titan_example
clean:
	rm -rf build-make-0 build-make-1
-include $(OBJECTS:.o=.d)
