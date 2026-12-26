.DEFAULT_GOAL := all
SHELL := /bin/sh

CXX ?= g++
MODE ?= release
ifeq ($(MODE),release)
MODE_FLAGS := -O2
else ifeq ($(MODE),debug)
MODE_FLAGS := -O0 -g -D_GLIBCXX_ASSERTIONS
else
$(error MODE must be release or debug)
endif
CXXFLAGS ?= $(MODE_FLAGS)
COMMON_FLAGS := -std=c++17 -Wall -Wextra -Wpedantic -UNDEBUG
BUILD_DIR := build/linux/$(MODE)

HEADERS := $(wildcard include/*.hpp)
TEST_SOURCES := $(wildcard tests/*_test.cpp)
SUPPORT_SOURCES := $(wildcard tests/support/*_support.cpp)
EXAMPLE_SOURCES := $(wildcard examples/*.cpp)
TEST_NAMES := $(patsubst tests/%.cpp,%,$(TEST_SOURCES))
EXAMPLE_NAMES := $(patsubst examples/%.cpp,%,$(EXAMPLE_SOURCES))
TEST_BINS := $(addprefix $(BUILD_DIR)/,$(TEST_NAMES))
EXAMPLE_BINS := $(addprefix $(BUILD_DIR)/,$(EXAMPLE_NAMES))
OBJECTS := $(patsubst %.cpp,$(BUILD_DIR)/obj/%.o,$(TEST_SOURCES) $(SUPPORT_SOURCES) $(EXAMPLE_SOURCES))

.PHONY: all tests examples test headers debug clean help
.DELETE_ON_ERROR:
.SECONDARY: $(OBJECTS)

all: tests examples
tests: $(TEST_BINS)
examples: $(EXAMPLE_BINS)

$(BUILD_DIR)/obj/%.o: %.cpp Makefile
	@mkdir -p "$(@D)"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON_FLAGS) -I include -MMD -MP -c "$<" -o "$@"

define TEST_RULE
$(BUILD_DIR)/$(1): $(BUILD_DIR)/obj/tests/$(1).o $(patsubst %.cpp,$(BUILD_DIR)/obj/%.o,$(wildcard tests/support/$(1)_support.cpp))
	$$(CXX) $$(LDFLAGS) $$^ $$(LDLIBS) -o "$$@"
endef
$(foreach name,$(TEST_NAMES),$(eval $(call TEST_RULE,$(name))))

define EXAMPLE_RULE
$(BUILD_DIR)/$(1): $(BUILD_DIR)/obj/examples/$(1).o
	$$(CXX) $$(LDFLAGS) $$^ $$(LDLIBS) -o "$$@"
endef
$(foreach name,$(EXAMPLE_NAMES),$(eval $(call EXAMPLE_RULE,$(name))))

headers:
	@set -e; for header in $(HEADERS); do \
		printf '[header] %s\n' "$$header"; \
		$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON_FLAGS) -I include -x c++ -fsyntax-only "$$header"; \
	done

test: headers all
	@set -e; for executable in $(TEST_BINS) $(EXAMPLE_BINS); do \
		printf '[run] %s\n' "$$executable"; \
		"$$executable"; \
	done
	@printf 'Passed %s test programs and %s examples (%s).\n' '$(words $(TEST_BINS))' '$(words $(EXAMPLE_BINS))' '$(MODE)'

debug:
	+$(MAKE) MODE=debug test

clean:
	rm -rf -- build/linux

help:
	@printf '%s\n' \
		'make                 Build Release tests and examples incrementally.' \
		'make -j2             Build with two parallel jobs.' \
		'make test            Check headers, build and run all tests and examples.' \
		'make debug           Build and run the Debug suite.' \
		'make headers         Check each header independently.' \
		'make clean           Remove only Makefile-generated Linux outputs.' \
		'make CXX=clang++     Select another compiler; clean first when changing flags or compiler.'

-include $(OBJECTS:.o=.d)
