"""Compile the cbzn README using the shared psym backend interface."""

from pathlib import Path

from psym.core.docs_backend import Backend, RenderJob
from psym.core.docs_template import Template


class ReadmeBackend(Backend):
    def build(self, ctx):
        yield RenderJob(
            template=Template.from_file(ctx.docs_root / "templates/readme.md.pf"),
            symbols=ctx.symbols,
            output_path=Path("readme/README.md"),
            fmt="md",
        )


PSYM_BACKEND = ReadmeBackend(
    requests={"code", "fs"},
    code=[Path("src/app/main.c")],
)
