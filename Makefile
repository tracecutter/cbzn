.PHONY: all help init init-git init-git-sanitize init-git-fork init-gh init-style \
        refresh build host-build FORCE \
        clean clean-build clean-docs docs-clean \
        check check-binary check-style check-lint reformat \
        test \
        docs docs-check docs-sync docs-legacy docs-psym docs-sphinx docs-psym-readme docs-psym-manpage docs-psym-sphinx manpath \
        docs-csym-readme docs-csym-manpage docs-csym-sphinx \
        preflight dist release pub-docs

.DEFAULT_GOAL := refresh

GIT_INIT_TARGETS       := init-git init-git-sanitize init-git-fork

# Git setup and standalone legacy docs do not need project metadata.
ifneq ($(filter-out $(GIT_INIT_TARGETS) docs-check docs-legacy manpath,$(or $(MAKECMDGOALS),refresh)),)
# Use cfig when installed. Source builds can read the manifest with Python.
CFIG                   := $(shell command -v cfig 2>/dev/null)
PYTHON3                ?= python3
ifeq ($(CFIG),)
define manifest-newline


endef

define read-manifest
import re, sys
if sys.version_info < (3, 11):
    sys.exit("Install cfig or use Python 3.11+ for the cproject.toml fallback.")
import tomllib
with open("cproject.toml", "rb") as stream:
    manifest = tomllib.load(stream)
if sys.argv[1] == "get":
    print(manifest["project"].get(sys.argv[2].removeprefix("project."), ""))
elif sys.argv[1] == "targets":
    configs = {}
    for name, target in manifest["targets"].items():
        fields = [target.get(field) for field in ("platform", "port", "view")]
        if not all(isinstance(item, str) and re.fullmatch("[a-z0-9][a-z0-9-]*", item)
                   for item in [name, *fields]):
            sys.exit(f"Invalid cproject.toml target: {name}")
        config = "/".join(fields)
        if config in configs.values():
            sys.exit(f"Duplicate cproject.toml target configuration: {config}")
        configs[name] = config
    for name, config in configs.items():
        print(f"{name}={config}")
endef
# GNU Make flattens newlines in shell commands. Restore them inside Python.
MANIFEST_READ          := "$(PYTHON3)" -c 'import sys; exec(sys.argv.pop(1).replace("@@", chr(10)))' '$(subst $(manifest-newline),@@,$(read-manifest))'
else
MANIFEST_READ          := "$(CFIG)"
endif

# Project metadata comes from cproject.toml.
export PROJECT_NAME    := $(strip $(shell $(MANIFEST_READ) get project.name))
export VERSION         := $(strip $(shell $(MANIFEST_READ) get project.version))
PROJECT_REPOSITORY     := $(strip $(shell $(MANIFEST_READ) get project.repository))
ifeq ($(PROJECT_NAME),)
$(error Could not resolve project.name from cproject.toml)
endif
ifeq ($(VERSION),)
$(error Could not resolve project.version from cproject.toml)
endif
override TAG           := v$(VERSION)
GITHUB_REPO            := $(patsubst %.git,%,$(patsubst https://github.com/%,%,$(filter https://github.com/%,$(PROJECT_REPOSITORY))))
endif

LLVM_BIN               := $(shell if command -v brew >/dev/null 2>&1; then brew --prefix llvm 2>/dev/null | sed 's|$$|/bin|'; fi)
UNCRUSTIFY             ?= uncrustify
CLANG_TIDY             ?= $(or $(wildcard $(LLVM_BIN)/clang-tidy),clang-tidy)
GH                     ?= gh
DOCS_TOOLS             := $(notdir $(patsubst %/Makefile,%,$(wildcard docs/*/Makefile)))
REMOTE                 ?= origin
STYLE_FILES            := $(sort $(filter %.c %.h %.m,$(shell find src include tests -type f)))
INCLUDE_FLAGS          := -Iinclude

BINARY_BASE            ?= HEAD

define ensure-github-repo
	@test -n "$(GITHUB_REPO)" || { echo 'Set project.repository to a GitHub repository URL in cproject.toml.' >&2; exit 1; }
endef

# Application build, packaging, and test recipes.
include cbzn.mk

all: clean check refresh docs test

help:
	@echo 'init        Check local build prerequisites'
	@echo 'init-git    Initialize local Git on main and make the first commit'
	@echo 'init-git-sanitize  Keep main and its history, remove other local branches, tags, and origin'
	@echo 'init-git-fork      Run init-git-sanitize on a prototype fork'
	@echo 'init-gh     Create or verify the private GitHub repository'
	@echo 'test        Run render, audio, CLI and generated-doc checks'
	@echo 'docs        Compile psym docs and render the Sphinx User Guide'
	@echo 'docs-sync   Copy the generated README to the repository root'
	@echo 'manpath     Print the export for locally built manpages'
	@echo 'docs-psym   Compile the README and manpage'
	@echo 'docs-sphinx Compile the guide source and render HTML'
	@echo 'check-style Verify C and Objective-C formatting with Uncrustify'
	@echo 'check       Compare binaries first, then run preflight'
	@echo 'check-binary Compare clean builds against BINARY_BASE (default HEAD)'
	@echo 'check-lint  Run Clang static analysis on selected C sources'
	@echo 'reformat    Apply .uncrustify.cfg in place'
	@echo 'preflight   Validate metadata, check style and lint, test and package'
	@echo 'dist        Package host binaries with the inherited license notice'
	@echo 'release     Preflight, push main and its version tag, and publish the bundle'
	@echo 'pub-docs    Dispatch the GitHub Pages documentation workflow'
	@echo 'refresh     Build and link the selected host executable (default)'
	@echo 'clean       Remove build artifacts'
	+@$(MAKE) --no-print-directory help-project

init: init-style
	@command -v "$(GCC)" >/dev/null || { echo "Missing C compiler $(GCC)" >&2; exit 1; }
	@command -v python3 >/dev/null || { echo "Missing python3 for generated docs" >&2; exit 1; }
	@if [ "$$(uname -s)" = Darwin ]; then command -v "$(OBJC)" >/dev/null; fi

init-git:
	@set -e; \
		if git rev-parse --git-dir >/dev/null 2>&1; then \
			echo 'Already inside a Git repository. To clean a prototype fork, run make init-git-fork at its root.' >&2; \
			exit 1; \
		fi; \
		git init --initial-branch=main; \
		git add -A; \
		git commit -m 'Initial commit'

init-git-sanitize:
	@set -e; \
		root=$$(git rev-parse --show-toplevel 2>/dev/null) && test "$$root" = "$$(pwd -P)" || { \
			echo 'Run this target from the root of the forked Git repository.' >&2; exit 1; }; \
		status=$$(git status --porcelain); \
		test -z "$$status" || { echo 'Commit or stash local changes before sanitizing the fork.' >&2; exit 1; }; \
		if git show-ref --verify --quiet refs/heads/main; then git switch main; else git switch -c main; fi; \
		branches=$$(git for-each-ref --format='%(refname:short)' refs/heads); \
		for branch in $$branches; do \
			if [ "$$branch" != main ]; then git branch -D -- "$$branch"; fi; \
		done; \
		tags=$$(git tag --list); \
		for tag in $$tags; do git tag -d -- "$$tag"; done; \
		if git remote get-url origin >/dev/null 2>&1; then git remote remove origin; fi; \
		echo 'Local Git fork sanitized.'

init-git-fork: init-git-sanitize

init-gh:
	$(call ensure-github-repo)
	@if ! $(GH) repo view "$(GITHUB_REPO)" --json nameWithOwner >/dev/null 2>&1; then \
	  $(GH) repo create "$(GITHUB_REPO)" --private || exit 1; \
	fi
	@$(GH) repo view "$(GITHUB_REPO)" --json visibility,viewerPermission,url \
	  --jq 'if .visibility == "PRIVATE" and (.viewerPermission == "ADMIN" or .viewerPermission == "MAINTAIN" or .viewerPermission == "WRITE") then .url else error("Expected a private repository with write access") end'

init-style:
	@command -v "$(UNCRUSTIFY)" >/dev/null || { echo "Missing Uncrustify. Install uncrustify or set UNCRUSTIFY." >&2; exit 1; }

# ------------------------------------------------------------
# Development build and cleanup
# ------------------------------------------------------------

refresh: build

clean: clean-build clean-docs

FORCE:

# ------------------------------------------------------------
# Checks and formatting
# ------------------------------------------------------------

check: check-binary
	+$(MAKE) preflight

check-binary:
	+python3 tests/check_binaries.py "$(BINARY_BASE)" "$(MAKE)"

check-style: init-style
	"$(UNCRUSTIFY)" -q -c .uncrustify.cfg --check $(STYLE_FILES)

check-lint:
	$(CLANG_TIDY) $(LINT_FILES) --checks='-*,clang-analyzer-*' --warnings-as-errors='*' -- -std=gnu99 $(INCLUDE_FLAGS)

reformat: init-style
	"$(UNCRUSTIFY)" -q -c .uncrustify.cfg --replace --no-backup $(STYLE_FILES)

# ------------------------------------------------------------
# Tests
# ------------------------------------------------------------

test: test-project docs-check

# ------------------------------------------------------------
# Documentation
# ------------------------------------------------------------

docs: $(addprefix docs-,$(DOCS_TOOLS))

$(addprefix docs-,$(DOCS_TOOLS)):
	+$(MAKE) -C docs/$(patsubst docs-%,%,$@)

docs-sphinx: docs-psym-sphinx

docs-csym-readme: docs-psym-readme
docs-csym-manpage: docs-psym-manpage
docs-csym-sphinx: docs-psym-sphinx

docs-psym-readme docs-psym-manpage docs-psym-sphinx:
	+$(MAKE) -C docs/psym $(patsubst docs-psym-%,%,$@)

docs-sync: docs-psym-readme
	+$(MAKE) -C docs/psym sync

docs-clean: clean-docs

clean-docs:
	+@set -e; for tool in $(DOCS_TOOLS); do $(MAKE) -C "docs/$$tool" clean; done

docs-check:
	./docs/legacy/generate_docs.py --check

docs-legacy:
	./docs/legacy/generate_docs.py

manpath:
	@echo "export MANPATH=\"$(CURDIR)/docs/psym/_build/manpage:$$HOME/.local/share/man:$$(manpath)\""

# ------------------------------------------------------------
# Distribution, release, and publication
# ------------------------------------------------------------

dist: dist-project

preflight: init check-style check-lint test dist

release:
	$(call ensure-github-repo)
	@test "$$(git branch --show-current)" = main || { echo 'Release from main' >&2; exit 1; }
	@test -z "$$(git status --porcelain)" || { echo 'Release requires a clean tree' >&2; exit 1; }
	@git cat-file -e HEAD:LICENSE
	@command -v "$(GH)" >/dev/null || { echo 'Release requires gh' >&2; exit 1; }
	@url=$$(git remote get-url --push "$(REMOTE)") && case "$$url" in \
	  git@github.com:$(GITHUB_REPO).git|https://github.com/$(GITHUB_REPO).git|https://github.com/$(GITHUB_REPO)) ;; \
	  *) echo "Release remote must point to $(GITHUB_REPO)" >&2; exit 1 ;; \
	esac
	@if git show-ref --verify --quiet "refs/tags/$(TAG)"; then \
	  test "$$(git rev-parse "$(TAG)^{}")" = "$$(git rev-parse HEAD)" || \
	    { echo "$(TAG) already points to another commit. Bump project.version." >&2; exit 1; }; \
	fi
	$(MAKE) preflight
	@test -z "$$(git status --porcelain)" || { echo 'Preflight changed the working tree' >&2; exit 1; }
	@git show-ref --verify --quiet "refs/tags/$(TAG)" || git tag -a "$(TAG)" -m "$(PROJECT_NAME) $(TAG)"
	git push --atomic "$(REMOTE)" refs/heads/main "refs/tags/$(TAG)"
	$(GH) release create "$(TAG)" "$(DIST_ARCHIVE)" --repo "$(GITHUB_REPO)" --verify-tag --generate-notes

pub-docs: docs-check
	$(call ensure-github-repo)
	$(GH) workflow run docs.yml --repo "$(GITHUB_REPO)"
