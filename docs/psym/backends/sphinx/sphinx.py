"""Compile the tool-neutral source projection for Sphinx."""

from pathlib import Path

from psym.core.docs_backend import Backend, RenderJob
from psym.core.docs_template import Template


class SphinxBackend(Backend):
    def build(self, ctx):
        root = ctx.docs_root / "templates/sphinx"
        for path in sorted(root.rglob("*.md.pf")):
            yield RenderJob(
                template=Template.from_file(path),
                symbols=ctx.symbols.clone(),
                output_path=Path("sphinx") / path.relative_to(root).with_suffix(""),
                fmt="md",
            )


PSYM_BACKEND = SphinxBackend(
    requests={"code", "fs"},
    code=[
        Path("src/app/main.c"),
        Path("src/app/options.c"),
        Path("src/audio/engine.c"),
        Path("src/game/encounter.c"),
        Path("src/render/graphics.c"),
        Path("src/port/macos/cocoa.m"),
        Path("src/port/terminal/terminal.c"),
        Path("src/port/sdl/sdl.c"),
        Path("src/port/posix/services.c"),
    ],
)
