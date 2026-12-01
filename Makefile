.PHONY: all help init init-git init-git-sanitize init-git-fork init-gh init-style \
        refresh build host-build FORCE \
        clean clean-build clean-docs docs-clean \
        check check-binary check-style check-lint reformat \
        test \
        docs docs-check docs-sync docs-legacy manpath \
        docs-csym-readme docs-csym-manpage docs-csym-sphinx \
        preflight dist release pub-docs

.DEFAULT_GOAL := refresh

GIT_INIT_TARGETS       := init-git init-git-sanitize init-git-fork

include npkg.mk

override TAG           := v$(VERSION)
GITHUB_REPO            := $(patsubst %.git,%,$(patsubst https://github.com/%,%,$(filter https://github.com/%,$(PROJECT_REPOSITORY))))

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
	@echo 'init-gh     Create or verify the GitHub repository and seed gh-pages'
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
	@echo 'preflight   Build, test and package; also check style and lint on macOS'
	@echo 'dist        Package host binaries with the inherited license notice'
	@echo 'release     Preflight, push main and its version tag, and publish the bundle'
	@echo 'pub-docs    Build and publish the Sphinx guide to gh-pages'
	@echo 'refresh     Build and link the selected host executable (default)'
	@echo 'clean       Remove build artifacts'
	+@$(MAKE) --no-print-directory help-project

init: $(if $(BUILD_STYLE_CHECK),init-style)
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
	@command -v "$(GH)" >/dev/null || { echo 'Install the GitHub CLI (gh) first.' >&2; exit 1; }
	@if ! $(GH) repo view "$(GITHUB_REPO)" --json nameWithOwner >/dev/null 2>&1; then \
	  $(GH) repo create "$(GITHUB_REPO)" --private || exit 1; \
	fi
	@set -eu; \
		remote_url=$$($(GH) repo view "$(GITHUB_REPO)" --json viewerPermission,sshUrl \
			--jq 'if (.viewerPermission == "ADMIN" or .viewerPermission == "MAINTAIN" or .viewerPermission == "WRITE") then .sshUrl else error("Expected a repository with write access") end'); \
		test -n "$$remote_url"; \
		ref=refs/heads/gh-pages; \
		remote_tip=$$(git ls-remote "$$remote_url" "$$ref"); \
		if [ -n "$$remote_tip" ]; then \
			echo "ℹ️ gh-pages already exists; leaving it in place."; \
		else \
			echo "🌐 Initializing gh-pages…"; \
			tmp=$$(mktemp -d); \
			trap 'rm -rf "$$tmp"' EXIT; \
			echo '<!doctype html><meta charset="utf-8"><title>Documentation</title><p>Documentation branch initialized.</p>' > "$$tmp/index.html"; \
			touch "$$tmp/.nojekyll"; \
			git -C "$$tmp" init -q -b gh-pages; \
			git -C "$$tmp" add -- index.html .nojekyll; \
			git -C "$$tmp" commit -qm "Initialize gh-pages"; \
			git -C "$$tmp" push --force-with-lease="$$ref:" "$$remote_url" "$$ref:$$ref"; \
		fi; \
		echo "✅ GitHub project ready."; \
		echo "ℹ️ To enable Pages, select Deploy from a branch → gh-pages → / (root) in Settings → Pages."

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
	+$(MAKE) check-style check-lint preflight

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

docs:
	@echo "📚 Building documentation…"
	+@set -e; for tool in $(DOCS_TOOLS); do $(MAKE) "docs-$$tool"; done

docs-csym-readme: docs-psym-readme
docs-csym-manpage: docs-psym-manpage
docs-csym-sphinx: docs-psym-sphinx

docs-sync:
	@echo "🔄 Syncing generated documentation…"
	+@set -e; for tool in $(DOCS_TOOLS); do $(MAKE) "docs-$$tool-sync"; done

docs-%:
	+@set -e; rest=$*; \
		tool=$${rest%%-*}; backend=$${rest#*-}; \
		if [ "$$tool" = "$$backend" ]; then backend=; fi; \
		if [ ! -f "docs/$$tool/Makefile" ]; then \
			if [ -n "$$backend" ]; then echo "❌ Unknown docs tool: $$tool" >&2; exit 1; fi; \
			echo "ℹ️ Skipping $$tool (no Makefile)"; \
		elif [ -n "$$backend" ]; then \
			echo "🔧 Building docs/$$tool target $$backend"; \
			$(MAKE) -C "docs/$$tool" --no-print-directory "$$backend"; \
		else \
			echo "🔧 Building docs/$$tool"; \
			$(MAKE) -C "docs/$$tool" --no-print-directory; \
		fi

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

preflight: init $(PREFLIGHT_DEV_CHECKS) test dist
	@echo "✅ Takeoff clearance granted for $(PROJECT_NAME) $(VERSION)"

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
	@echo "🚀 Releasing $(PROJECT_NAME) $(VERSION)…"
	@git show-ref --verify --quiet "refs/tags/$(TAG)" || git tag -a "$(TAG)" -m "$(PROJECT_NAME) $(TAG)"
	git push --atomic "$(REMOTE)" refs/heads/main "refs/tags/$(TAG)"
	$(GH) release create "$(TAG)" "$(DIST_ARCHIVE)" --repo "$(GITHUB_REPO)" --verify-tag --generate-notes
	@echo "✅ GitHub release published: $(TAG)"

pub-docs: docs-check
	$(call ensure-github-repo)
	@test "$$(git branch --show-current)" = main || { echo 'Publish documentation from main.' >&2; exit 1; }
	@url=$$(git remote get-url --push "$(REMOTE)") && case "$$url" in \
	  git@github.com:$(GITHUB_REPO).git|https://github.com/$(GITHUB_REPO).git|https://github.com/$(GITHUB_REPO)) ;; \
	  *) echo "Documentation remote must point to $(GITHUB_REPO)" >&2; exit 1 ;; \
	esac
	@echo "🌐 Publishing documentation tools…"
	+@set -e; for tool in $(DOCS_TOOLS); do $(MAKE) "docs-$$tool-publish" REMOTE="$(REMOTE)"; done
