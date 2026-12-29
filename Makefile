# ========================================
# Compiler Configuration
# ========================================

CXX := clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS := -Iinclude

# macOS SDK configuration
ifeq ($(shell uname -s),Darwin)
    SDK_PATH := $(shell xcrun --show-sdk-path)
    CPPFLAGS += -nostdinc++ -isystem "$(SDK_PATH)/usr/include/c++/v1"
endif

# ========================================
# Distance Test Configuration
# ========================================

DISTANCE_TARGET := distance_tests

DISTANCE_SOURCES := src/Distance.cpp \
                    test/test_distance/test_distance.cpp

DISTANCE_HEADERS := include/Distance.h

# ========================================
# Shot Tracker Test Configuration
# ========================================

SHOT_TARGET := shot_tracker_tests

SHOT_SOURCES := src/Distance.cpp \
                src/ShotTracker.cpp \
                test/test_shot_tracker/test_shot_tracker.cpp

SHOT_HEADERS := include/Distance.h \
                include/ShotTracker.h

# ========================================
# Build Targets
# ========================================

.PHONY: all test test-distance test-shot clean

all: $(DISTANCE_TARGET) $(SHOT_TARGET)

$(DISTANCE_TARGET): $(DISTANCE_SOURCES) $(DISTANCE_HEADERS) Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DISTANCE_SOURCES) -o $(DISTANCE_TARGET)

$(SHOT_TARGET): $(SHOT_SOURCES) $(SHOT_HEADERS) Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(SHOT_SOURCES) -o $(SHOT_TARGET)

# ========================================
# Individual Test Suites
# ========================================

test-distance: $(DISTANCE_TARGET)
	./$(DISTANCE_TARGET)

test-shot: $(SHOT_TARGET)
	./$(SHOT_TARGET)

# ========================================
# Run All Tests
# ========================================

test: test-distance test-shot
	@echo ""
	@echo "========================================"
	@echo " ALL 16 UNIT TESTS PASSED"
	@echo "========================================"

# ========================================
# Clean Generated Executables
# ========================================

clean:
	rm -f $(DISTANCE_TARGET) $(SHOT_TARGET)