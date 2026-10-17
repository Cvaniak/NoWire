.PHONY: all fmt fmt-check lint test build build-all clean help

all: build

help:
	@echo "NoWire Library Task Runner"
	@echo "  make fmt        - Format all source files with clang-format"
	@echo "  make fmt-check  - Verify formatting without modifying files"
	@echo "  make lint       - Run static analysis with clang-tidy and cppcheck via pio"
	@echo "  make test       - Run native host unit tests"
	@echo "  make build      - Compile library with basic example for default ESP32 target"
	@echo "  make build-all  - Compile library across ESP32, ESP32-S3, ESP32-C3, and ESP8266"
	@echo "  make clean      - Clean build artifacts"

SRC_FILES := $(shell find include src examples test -type f \( -name "*.hpp" -o -name "*.h" -o -name "*.cpp" \))

fmt:
	@which clang-format >/dev/null 2>&1 || { echo "clang-format not found in PATH. Install with: sudo pacman -S clang"; exit 1; }
	@echo "Formatting C++ files..."
	@clang-format -i $(SRC_FILES)
	@echo "Done."

fmt-check:
	@which clang-format >/dev/null 2>&1 || { echo "clang-format not found in PATH. Install with: sudo pacman -S clang"; exit 1; }
	@echo "Checking C++ file formatting..."
	@clang-format --dry-run --Werror $(SRC_FILES)
	@echo "Formatting OK."

lint:
	@echo "Running static analysis..."
	@pio check -e esp32

test:
	@echo "Running native unit tests..."
	@pio test -e native

build:
	@echo "Building ESP32 target..."
	@pio run -e esp32

build-all:
	@echo "Building all matrix targets..."
	@pio run -e esp32 -e esp32s3 -e esp32c3 -e esp8266

clean:
	@echo "Cleaning PlatformIO build artifacts..."
	@pio run -t clean
