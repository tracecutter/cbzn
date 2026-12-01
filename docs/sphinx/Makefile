SPHINXBUILD ?= sphinx-build
SOURCEDIR ?= ../psym/_build/sphinx
MANPAGE ?= ../psym/_build/manpage/man6/cbzn.6
BUILDDIR := _build
REMOTE ?= origin

.DEFAULT_GOAL := html
.PHONY: html pull-upstream sync publish clean

pull-upstream:
	+$(MAKE) -C ../psym sphinx manpage

html: pull-upstream
	@test -f "$(SOURCEDIR)/index.md" || { echo 'Missing psym projection. Run make docs-psym-sphinx from the project root.' >&2; exit 1; }
	@test -f "$(MANPAGE)" || { echo 'Missing psym manpage. Run make docs-psym-manpage from the project root.' >&2; exit 1; }
	$(SPHINXBUILD) -W -b html -c . "$(SOURCEDIR)" "$(BUILDDIR)/html"
	cp "$(MANPAGE)" "$(BUILDDIR)/html/cbzn.6"

sync:
	@echo "ℹ️ Repo in sync for Sphinx docs."

publish: html
	@echo "🌐 Publishing documentation to GitHub Pages…"
	@set -eu; \
		remote_url=$$(git remote get-url --push "$(REMOTE)"); \
		ref=refs/heads/gh-pages; \
		remote_tip=$$(git ls-remote "$$remote_url" "$$ref"); \
		expected=$$(echo "$$remote_tip" | cut -f1); \
		tmp=$$(mktemp -d); \
		trap 'rm -rf "$$tmp"' EXIT; \
		cp -R "$(BUILDDIR)/html/." "$$tmp/"; \
		touch "$$tmp/.nojekyll"; \
		git -C "$$tmp" init -q -b gh-pages; \
		git -C "$$tmp" add -A; \
		git -C "$$tmp" commit -qm "docs: publish $(VERSION)"; \
		echo "🚀 Pushing to gh-pages…"; \
		git -C "$$tmp" push --force-with-lease="$$ref:$$expected" "$$remote_url" "$$ref:$$ref"
	@echo "✔️ Documentation published."

clean:
	rm -rf "$(BUILDDIR)"
