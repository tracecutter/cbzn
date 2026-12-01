SPHINXBUILD ?= sphinx-build
SOURCEDIR ?= ../psym/_build/sphinx
BUILDDIR := _build

.DEFAULT_GOAL := html
.PHONY: html clean

html:
	@test -f "$(SOURCEDIR)/index.md" || { echo 'Missing csym projection. Run make docs-csym-sphinx from the project root.' >&2; exit 1; }
	$(SPHINXBUILD) -W -b html -c . "$(SOURCEDIR)" "$(BUILDDIR)/html"

clean:
	rm -rf "$(BUILDDIR)"
