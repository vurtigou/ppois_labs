CXX ?= g++
AR ?= ar
GCOV ?= gcov
PYTHON ?= python3
BUILD_DIR ?= build
CPPFLAGS += -Iinclude
CXXFLAGS ?= -O2
CXXFLAGS += -std=c++20 -Wall -Wextra -Wpedantic

APP_SOURCES := $(wildcard main.cpp src/main.cpp app/*.cpp)
MODEL_SOURCES := $(filter-out $(APP_SOURCES),$(wildcard src/*.cpp))
RETRY_SOURCES := tests/test_retry.cpp tests/allocation_failure.cpp
UNIT_SOURCES := $(filter-out $(RETRY_SOURCES),$(wildcard tests/*.cpp))
MODEL_OBJECTS := $(MODEL_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
APP_OBJECTS := $(APP_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
UNIT_OBJECTS := $(UNIT_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
RETRY_OBJECTS := $(RETRY_SOURCES:%.cpp=$(BUILD_DIR)/%.o)
OBJECTS := $(MODEL_OBJECTS) $(APP_OBJECTS) $(UNIT_OBJECTS) $(RETRY_OBJECTS)
MODEL_LIBRARY := $(BUILD_DIR)/liblab3.a

ifneq ($(strip $(APP_OBJECTS)),)
APP_TARGET := $(BUILD_DIR)/lab3
endif

.PHONY: all test coverage coverage-run clean
all: $(MODEL_LIBRARY) $(APP_TARGET)

$(MODEL_LIBRARY): $(MODEL_OBJECTS)
	@mkdir -p $(@D)
	$(AR) rcs $@ $^

ifneq ($(strip $(APP_TARGET)),)
$(APP_TARGET): $(APP_OBJECTS) $(MODEL_LIBRARY)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@
endif

$(BUILD_DIR)/unit_tests: $(UNIT_OBJECTS) $(MODEL_LIBRARY)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/retry_tests: $(RETRY_OBJECTS) $(MODEL_LIBRARY)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

test: $(BUILD_DIR)/unit_tests $(BUILD_DIR)/retry_tests $(APP_TARGET)
	$(BUILD_DIR)/unit_tests
	$(BUILD_DIR)/retry_tests

coverage:
	$(MAKE) BUILD_DIR="$(BUILD_DIR)/coverage" CXXFLAGS="-std=c++20 -O0 -g -Wall -Wextra -Wpedantic --coverage" LDFLAGS="--coverage" coverage-run

coverage-run: $(BUILD_DIR)/unit_tests $(BUILD_DIR)/retry_tests
	find "$(BUILD_DIR)" -name '*.gcda' -delete
	$(BUILD_DIR)/unit_tests
	$(BUILD_DIR)/retry_tests
	$(PYTHON) coverage/check_coverage.py "$(GCOV)" "$(BUILD_DIR)" unit-coverage.txt

clean:
	rm -rf "$(BUILD_DIR)"

-include $(OBJECTS:.o=.d)
