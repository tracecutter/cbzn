PROJECT_ROOT := $(abspath ../..)
BUILD_ROOT := _build
PSYM ?= psym
SENTINEL := csym :: documentation rendered from source.

.DEFAULT_GOAL := all
.PHONY: all check-tool readme manpage sphinx sync publish clean

all: readme manpage

check-tool:
	@command -v "$(PSYM)" >/dev/null || { echo 'Missing psym. Install it or set PSYM=/path/to/psym.' >&2; exit 1; }

readme: check-tool
	cd "$(PROJECT_ROOT)" && "$(PSYM)" docs --force $@

manpage: check-tool
	+$(MAKE) -C "$(PROJECT_ROOT)" terminal
	cd "$(PROJECT_ROOT)" && "$(PSYM)" docs --force $@

sphinx: check-tool
	cd "$(PROJECT_ROOT)" && "$(PSYM)" docs --force $@
	@test -f "$(BUILD_ROOT)/sphinx/index.md"
	cp parts/audio_pipeline.dot "$(BUILD_ROOT)/sphinx/"

sync: readme
	@test -f "$(BUILD_ROOT)/readme/README.md" || { echo 'Missing compiled README.' >&2; exit 1; }
	@if [ -f "$(PROJECT_ROOT)/README.md" ] && ! grep -Fq "$(SENTINEL)" "$(PROJECT_ROOT)/README.md"; then \
		echo 'Review and adopt the generated README manually before using docs-sync.' >&2; exit 1; \
	fi
	cp "$(BUILD_ROOT)/readme/README.md" "$(PROJECT_ROOT)/README.md"

publish:
	@echo "ℹ️ No external publish step for psym docs."

clean:
	rm -rf "$(BUILD_ROOT)"
