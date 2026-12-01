"""Compile the CBZN game manual using the shared psym backend interface."""

from pathlib import Path

from psym.core.docs_backend import Backend, RenderJob
from psym.core.docs_template import Template


class ManpageBackend(Backend):
    def render_literal(self, value, *, lang, indent):
        lines = [".nf"]
        for line in value.rstrip().splitlines():
            escaped = line.replace(chr(92), r"\e").replace("-", r"\-")
            lines.append(indent + r"\&" + escaped)
        lines.append(".fi")
        return "\n".join(lines)

    def build(self, ctx):
        yield RenderJob(
            template=Template.from_file(ctx.docs_root / "templates/manpage/manpage.nr.pf"),
            symbols=ctx.symbols,
            output_path=Path("manpage/man6/cbzn.6"),
            fmt="nroff",
            render_hooks=self,
        )


PSYM_BACKEND = ManpageBackend(
    requests={"project", "code", "dynamic"},
    code=[Path("src/app/main.c")],
)
