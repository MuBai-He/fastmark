MACOS_BUILD := dist/macos
QT_PREFIX = $(shell brew --prefix qtbase)
QT_SVG_PREFIX = $(shell brew --prefix qtsvg)
MACOS_DEPS := $(MACOS_BUILD)/deps
APP_DIR ?= /Applications

.PHONY: all macos install test clean
all: macos

ifeq ($(shell uname -s),Darwin)
macos: $(MACOS_DEPS)/.built
	$(macos_cargo) build --release --locked --target-dir "$(MACOS_BUILD)/cargo"
	bash scripts/package-macos.sh "$(CURDIR)/$(MACOS_BUILD)" "$(QT_PREFIX)" "$(QT_SVG_PREFIX)"

install: macos
	bash scripts/install-macos.sh "$(MACOS_BUILD)/Fastmark.app" "$(APP_DIR)"

test: $(MACOS_DEPS)/.built
	$(macos_cargo) test --release --locked --target-dir "$(MACOS_BUILD)/cargo" $(TEST_ARGS)

$(MACOS_DEPS)/.built: scripts/build-macos-deps.sh
	bash "$<" "$(CURDIR)/$(MACOS_DEPS)" "$(QT_PREFIX)" "$(QT_SVG_PREFIX)"
	touch "$@"

macos_cargo = CMAKE_PREFIX_PATH="$(CURDIR)/$(MACOS_DEPS)/install:$(QT_PREFIX):$(QT_SVG_PREFIX)$${CMAKE_PREFIX_PATH:+:$$CMAKE_PREFIX_PATH}" cargo
else
macos install test:
	@echo 'The Makefile builds Fastmark on macOS. On Linux, use cargo build --release --locked.' >&2
	@exit 1
endif

clean:
	rm -rf "$(MACOS_BUILD)"
