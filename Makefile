# ========================================
# Compiler Configuration
# ========================================

CXX := clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS := -Iinclude

ifeq ($(shell uname -s),Darwin)
    SDK_PATH := $(shell xcrun --show-sdk-path)
    CPPFLAGS += -nostdinc++ -isystem "$(SDK_PATH)/usr/include/c++/v1"
endif

# ========================================
# Distance Tests
# ========================================

DISTANCE_TARGET := distance_tests

DISTANCE_SOURCES := src/Distance.cpp \
                    test/test_distance/test_distance.cpp

DISTANCE_HEADERS := include/Distance.h

# ========================================
# Shot Tracker Tests
# ========================================

SHOT_TARGET := shot_tracker_tests

SHOT_SOURCES := src/Distance.cpp \
                src/ShotTracker.cpp \
                test/test_shot_tracker/test_shot_tracker.cpp

SHOT_HEADERS := include/Distance.h \
                include/ShotTracker.h \
                include/Coordinate.h

# ========================================
# Golf Course Tests
# ========================================

COURSE_TARGET := golf_course_tests

COURSE_SOURCES := src/Distance.cpp \
                  src/GolfCourse.cpp \
                  test/test_golf_course/test_golf_course.cpp

COURSE_HEADERS := include/Distance.h \
                  include/GolfCourse.h \
                  include/Coordinate.h \
                  include/courses/JonesCreek.h

# ========================================
# Build Targets
# ========================================

.PHONY: all test test-distance test-shot test-course test-map test-hazard test-gps test-battery test-logger test-analysis test-timing clean

all: $(DISTANCE_TARGET) $(SHOT_TARGET) $(COURSE_TARGET) map_tests hazard_tests gps_tests battery_tests logger_tests timing_tests navigation_tests

$(DISTANCE_TARGET): $(DISTANCE_SOURCES) $(DISTANCE_HEADERS) Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DISTANCE_SOURCES) -o $(DISTANCE_TARGET)

$(SHOT_TARGET): $(SHOT_SOURCES) $(SHOT_HEADERS) Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(SHOT_SOURCES) -o $(SHOT_TARGET)

$(COURSE_TARGET): $(COURSE_SOURCES) $(COURSE_HEADERS) Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(COURSE_SOURCES) -o $(COURSE_TARGET)

# ========================================
# Individual Test Suites
# ========================================

test-distance: $(DISTANCE_TARGET)
	./$(DISTANCE_TARGET)

test-shot: $(SHOT_TARGET)
	./$(SHOT_TARGET)

test-course: $(COURSE_TARGET)
	python3 -m unittest discover -s test/test_golf_course -p "test_*.py"
	./$(COURSE_TARGET)

# ========================================
# Run All Tests
# ========================================

test: test-round test-distance test-shot test-course test-map test-hazard test-gps test-battery test-logger test-analysis test-timing test-replay test-navigation
	@echo ""
	@echo "========================================"
	@echo " ALL TEST SUITES PASSED"
	@echo "========================================"

# ========================================
# Clean
# ========================================

clean:
	rm -f detail_tests round_tests $(DISTANCE_TARGET) $(SHOT_TARGET) $(COURSE_TARGET) map_tests hazard_tests gps_tests battery_tests logger_tests timing_tests timing_replay field_replay gps_sweep navigation_tests

MAP_SOURCES := src/HoleMap.cpp src/Distance.cpp test/test_map/test_map.cpp
map_tests: test/test_map/camera_checks.h $(MAP_SOURCES) $(COURSE_HEADERS) include/HoleMap.h include/MapCamera.h include/CourseLayer.h include/courses/Details.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(MAP_SOURCES) -o map_tests

test-map: map_tests detail_tests
	./map_tests
	./detail_tests

.PHONY: course-data check-course
course-data:
	python3 tools/build_greens.py
	python3 tools/import_hole.py
	python3 tools/build_details.py

check-course:
	python3 tools/validate_course.py
	python3 tools/build_greens.py --check
	python3 tools/import_hole.py --check
	python3 tools/build_details.py --check

HAZARD_SOURCES := src/Hazard.cpp src/HoleMap.cpp src/Distance.cpp test/test_hazard/test_hazard.cpp
hazard_tests: $(HAZARD_SOURCES) $(COURSE_HEADERS) include/Hazard.h include/HoleMap.h include/courses/Details.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(HAZARD_SOURCES) -o $@

test-hazard: hazard_tests
	./hazard_tests

GPS_SOURCES := src/GpsFilter.cpp src/Distance.cpp test/test_gps/test_gps.cpp
gps_tests: $(GPS_SOURCES) include/Coordinate.h include/Distance.h include/GpsFilter.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(GPS_SOURCES) -o $@

test-gps: gps_tests
	./gps_tests

.PHONY: tune-gps
tune-gps: gps_sweep
	./gps_sweep

gps_sweep: tools/gps_sweep.cpp src/GpsFilter.cpp src/Distance.cpp include/GpsFilter.h include/Distance.h include/Coordinate.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -O2 tools/gps_sweep.cpp src/GpsFilter.cpp src/Distance.cpp -o $@

.PHONY: tune-stops
tune-stops: gps_sweep
	./gps_sweep --stops

battery_tests: test/test_battery/test_battery.cpp include/Battery.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@

test-battery: battery_tests
	./battery_tests

LOG_SOURCES := src/FieldLog.cpp src/LogRow.cpp test/test_logger/test_logger.cpp
logger_tests: $(LOG_SOURCES) include/LoopTiming.h include/FieldLog.h include/Battery.h include/GpsFilter.h include/Coordinate.h $(wildcard test/test_logger/stubs/*.h) Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -Itest/test_logger/stubs $(LOG_SOURCES) -o $@

test-logger: logger_tests
	python3 test/test_logger/roundtrip.py

test-analysis:
	python3 test/test_analysis/test_analysis.py

timing_tests: test/test_timing/test_timing.cpp include/LoopTiming.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< -o $@

test-timing: timing_tests timing_replay
	./timing_tests
	python3 test/test_timing/test_timing.py

timing_replay: tools/replay_timing.cpp src/GpsFilter.cpp src/Distance.cpp include/GpsFilter.h include/Distance.h include/Coordinate.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tools/replay_timing.cpp src/GpsFilter.cpp src/Distance.cpp -o $@

field_replay: tools/field_replay.cpp src/GpsFilter.cpp src/Distance.cpp include/GpsFilter.h include/Distance.h include/Coordinate.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -O2 tools/field_replay.cpp src/GpsFilter.cpp src/Distance.cpp -o $@

.PHONY: test-replay
test-replay: field_replay
	python3 test/test_replay/test_replay.py

.PHONY: test-navigation check-jitter
navigation_tests: test/test_navigation/test_navigation.cpp src/Navigation.cpp include/Navigation.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) src/Navigation.cpp $< -o $@

test-navigation: navigation_tests
	./navigation_tests

# Retain the original high-noise performance target as a separate benchmark.
check-jitter: gps_tests
	./gps_tests --check-jitter

.PHONY: review-course
review-course:
	python3 tools/collect_greens.py

.PHONY: test-round
test-round: round_tests
	./round_tests

round_tests: test/test_round/test_round.cpp src/Round.cpp src/GolfCourse.cpp src/Distance.cpp include/Round.h include/TouchInput.h include/courses/Overviews.h $(COURSE_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) -o $@

DETAIL_SOURCES := src/Distance.cpp src/HoleMap.cpp src/Hazard.cpp src/Round.cpp test/test_map/test_course_maps.cpp
detail_tests: $(DETAIL_SOURCES) $(COURSE_HEADERS) include/Hazard.h include/HoleMap.h include/MapCamera.h include/CourseLayer.h include/Round.h include/courses/Details.h include/courses/Overviews.h Makefile
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DETAIL_SOURCES) -o $@
