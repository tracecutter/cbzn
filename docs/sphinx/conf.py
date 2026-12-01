"""Render the cbzn User Guide from the psym projection."""

project = "cbzn"
extensions = ["myst_parser", "sphinx.ext.graphviz"]
html_theme = "furo"
html_logo = "../psym/assets/anava-designs.png"
html_static_path = ["../psym/figures"]
html_theme_options = {"navigation_with_keys": True}
graphviz_output_format = "svg"
