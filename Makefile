ESPHOME_NAME ?= proflame2-test
ESPHOME_CONFIG ?= $(ESPHOME_NAME).yaml
WASI_SDK ?= /opt/wasi-sdk
WASI_SYSROOT ?= $(WASI_SDK)/share/wasi-sysroot

PRETTIER := $(shell command -v prettier 2> /dev/null)
CLANG_FORMAT := $(shell command -v clang-format 2> /dev/null)

FIRMWARE_FILE = .esphome/build/$(ESPHOME_NAME)/.pioenvs/$(ESPHOME_NAME)/firmware.bin

COMPONENT_FILES = $(shell find components/ -type f -name '*.cpp' -o -name '*.h' -o -name '*.py')

# All source files to be checked by clang-format
# Ignore wokwi-api.h for clean diffs as it is upstream provided
CLANG_FILES = $(shell find . -type f -path './.*' -prune -o \( -name '*.cpp' -o -name '*.c' -o -name '*.h' \) -a ! -name "wokwi-api.h" -print 2> /dev/null)

ifneq (,$(findstring xterm,${TERM}))
	BOLD	:= $(shell tput -Txterm bold)
	RED		:= $(shell tput -Txterm setaf 1)
	YELLOW	:= $(shell tput -Txterm setaf 3)
	RESET	:= $(shell tput -Txterm sgr0)
else
	BOLD	:= ""
	RED		:= ""
	YELLOW	:= ""
	RESET	:= ""
endif

.venv:
	uv sync

.PHONY: all
all: $(FIRMWARE_FILE) dist/proflame2.wasm dist/proflame2.json

.PHONY: clean
clean: .venv
	rm -rf dist
	uv run esphome clean $(ESPHOME_CONFIG)

dist:
	mkdir -p dist

dist/proflame2.json: dist
	cp wokwi/proflame2.chip.json dist/proflame2.json

$(FIRMWARE_FILE): .venv $(COMPONENT_FILES) $(ESPHOME_CONFIG)
	uv run esphome compile $(ESPHOME_CONFIG)
	touch $(FIRMWARE_FILE)

dist/proflame2.wasm: dist wokwi/proflame2.chip.c wokwi/wokwi-api.h
	$(WASI_SDK)/bin/clang --target=wasm32-wasip1 --sysroot $(WASI_SYSROOT) -nostartfiles -Wl,--import-memory -Wl,--export-table -Wl,--no-entry -Werror -std=c23 -o dist/proflame2.wasm wokwi/proflame2.chip.c

.PHONY: format
format:
	@echo "${BOLD}${YELLOW}Formatting Python with ruff...${RESET}"
	uv run ruff format
ifndef CLANG_FORMAT
	@echo "${BOLD}${RED}clang-format not found, skipping C/C++ formatting.${RESET}"
else
	@echo "${BOLD}${YELLOW}Formatting C/C++ with clang-format...${RESET}"
	$(CLANG_FORMAT) -i $(CLANG_FILES)
endif
ifndef PRETTIER
	@echo "${BOLD}${RED}Prettier not found, skipping formatting of remaining files.${RESET}"
else
	@echo "${BOLD}${YELLOW}Formatting remaining files with Prettier...${RESET}"
	$(PRETTIER) --write .
endif

.PHONY: update-wokwi-api
update-wokwi-api:
	curl -o wokwi/wokwi-api.h https://wokwi.com/api/chips/wokwi-api.h

.PHONY: test-component
test-component: .venv
	uv run esphome compile tests/components/proflame2/test.esp32-idf.yaml
	uv run esphome config tests/components/proflame2/validate.esp32-idf.yaml