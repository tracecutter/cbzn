# CBZN documentation inputs

The Makefile invokes `psym docs --force readme|manpage|sphinx` from the
project root. The project backends use the existing psym render-job
interface and its `PSYM_BACKEND` entry point. Their source paths are
relative to the repository root.

- `code.*` comes from the leading C or Objective-C documentation block.
  An uppercase heading followed by `[[symbol.name]]` starts a section.
  The next tagged heading or the end of the comment ends it.
- `fs.*` comes from `parts/`. File stems supply the symbol names.
- `project.version` comes from `cproject.toml`. `dynamic.meta.date` and
  `dynamic.cli.help.root` follow the psym namespaces. For the latter,
  the Makefile builds the host terminal target. The bundled C frontend runs
  `tool.psym.usage-command` from the project root and captures stdout as
  `literal.text` with a fixed locale and width. Run `make terminal` once
  before inspecting usage symbols directly with `psym docs --symtbl`.

psym writes README, manpage, and guide sources into `_build/` under this
directory. The Sphinx build reads the guide projection from
`_build/sphinx/` and writes HTML to `docs/sphinx/_build/html/`. The audio
DOT particle is copied into the projection for Sphinx to render.

`make docs` builds all three outputs. Sphinx HTML requires Sphinx,
MyST-Parser, and Graphviz. `make docs-sync` promotes a generated README
after the repository README has been adopted as a generated file.

For GitHub Pages, run `make docs-pages-sync` and review the generated Sphinx
sources and manpage under `docs/pages/`. Commit them with the source changes.
`make docs-pages` builds a preview at `_build/pages/html/index.html` using the
saved outputs. The Pages workflow runs the same build from the pushed commit
when dispatched by `make pub-docs`. It needs Sphinx, MyST, Furo, and Graphviz
but can build without psym or the game executable.
