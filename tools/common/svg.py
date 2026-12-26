# SPDX-License-Identifier: GPL-2.0-or-later
"""A few helpers to write SVG images and turn them into PNG files."""

import io
import subprocess
from html import escape

from PIL import Image

FONT = "Inter, DejaVu Sans"


def text(x, y, content, size, color, *, weight=500, anchor="middle", font=FONT):
    """Writes one line of text. `y` is the baseline."""
    return (
        f'<text x="{x:.0f}" y="{y:.0f}" font-size="{size}" fill="{color}" font-weight="{weight}" '
        f'text-anchor="{anchor}" font-family="{font}">{escape(content)}</text>'
    )


def centered_text(x, y, content, size, color, *, weight=600):
    """Writes one or more lines, centered on a point."""
    lines = content.split("\n")
    line_height = size * 1.2
    first_baseline = y - (len(lines) - 1) * line_height / 2 + size * 0.36
    return "".join(
        text(x, first_baseline + rank * line_height, line, size, color, weight=weight)
        for rank, line in enumerate(lines)
    )


def rectangle(x, y, width, height, *, radius=0, fill="none", stroke="none", stroke_width=0):
    """Draws a rectangle with round corners."""
    return (
        f'<rect x="{x:.0f}" y="{y:.0f}" width="{width:.0f}" height="{height:.0f}" rx="{radius}" '
        f'fill="{fill}" stroke="{stroke}" stroke-width="{stroke_width}"/>'
    )


def document(width, height, background, content):
    """Wraps shapes into a complete image."""
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">'
        f'<rect width="100%" height="100%" fill="{background}"/>{content}</svg>'
    )


def render(svg, width=None):
    """Converts an SVG document to a Pillow image."""
    options = ["-w", str(width)] if width else []
    png = subprocess.run(["rsvg-convert", *options], input=svg.encode(), capture_output=True, check=True).stdout
    return Image.open(io.BytesIO(png)).convert("RGB")
