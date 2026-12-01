# Read the project manifest for Make, with an optional cfig installation.

# Git setup and standalone legacy docs do not need project metadata.
ifneq ($(filter-out $(GIT_INIT_TARGETS) docs-check docs-legacy manpath,$(or $(MAKECMDGOALS),refresh)),)
# Use cfig when installed. Source builds can read the manifest with Python.
CFIG                   := $(shell command -v cfig 2>/dev/null)
PYTHON3                ?= python3
ifeq ($(CFIG),)
# Two blank lines are required for GNU Make to retain one newline.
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
endif
