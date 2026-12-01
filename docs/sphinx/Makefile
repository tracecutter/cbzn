SPHINXBUILD ?= sphinx-build
SOURCEDIR ?= ../psym/_build/sphinx
MANPAGE ?= ../psym/_build/manpage/man6/cbzn.6
BUILDDIR := _build

.DEFAULT_GOAL := html
.PHONY: html clean

html:
	@test -f "$(SOURCEDIR)/index.md" || { echo 'Missing csym projection. Run make docs-csym-sphinx from the project root.' >&2; exit 1; }
	@test -f "$(MANPAGE)" || { echo 'Missing psym manpage. Run make docs-psym-manpage from the project root.' >&2; exit 1; }
	$(SPHINXBUILD) -W -b html -c . "$(SOURCEDIR)" "$(BUILDDIR)/html"
	cp "$(MANPAGE)" "$(BUILDDIR)/html/cbzn.6"

clean:
	rm -rf "$(BUILDDIR)"
