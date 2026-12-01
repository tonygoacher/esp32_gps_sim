#!/usr/bin/env python3
"""Convert a CombatLR map.json file into a constexpr C++ MapConfig header.

Usage:
    python create_map_header.py path/to/map.json include/maps/MapName.h

The generated map symbol is derived from the output header name. For example,
include/maps/Oldham.h produces OldhamMap.
"""

from __future__ import annotations

import argparse
import json
import math
import re
import sys
from pathlib import Path
from typing import Any


def require_object(value: Any, field: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise ValueError(f"{field} must be a JSON object")
    return value


def require_number(value: Any, field: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{field} must be a number")
    result = float(value)
    if not math.isfinite(result):
        raise ValueError(f"{field} must be finite")
    return result


def require_integer(value: Any, field: str) -> int:
    number = require_number(value, field)
    if not number.is_integer():
        raise ValueError(f"{field} must be an integer")
    return int(number)


def require_point(value: Any, field: str) -> tuple[float, float]:
    obj = require_object(value, field)
    return (
        require_number(obj.get("Latitude"), f"{field}.Latitude"),
        require_number(obj.get("Longitude"), f"{field}.Longitude"),
    )


def cpp_number(value: float) -> str:
    """Format a finite Python float as a round-trippable C++ literal."""
    return repr(value)


def cpp_string(value: str) -> str:
    """Return a quoted C++ string literal with escaped content."""
    return json.dumps(value, ensure_ascii=True)


def cpp_char(value: str) -> str:
    """Return a single-quoted C++ character literal."""
    escaped = value.replace("\\", "\\\\").replace("'", "\\'")
    return "'" + escaped + "'"


def make_identifier(header_path: Path) -> str:
    """Turn the header filename into a legal, stable C++ map identifier."""
    words = re.findall(r"[A-Za-z0-9]+", header_path.stem)
    if not words:
        raise ValueError("header filename must contain letters or digits")
    base = "".join(word[0].upper() + word[1:] for word in words)
    if base[0].isdigit():
        base = "Map" + base
    return base if base.endswith("Map") else base + "Map"


def make_display_name(header_path: Path) -> str:
    words = re.findall(r"[A-Za-z0-9]+", header_path.stem)
    return " ".join(word[0].upper() + word[1:] for word in words)


def generate_header(map_data: dict[str, Any], header_path: Path) -> str:
    version = require_integer(map_data.get("Version"), "Version")

    image = require_object(map_data.get("Image"), "Image")
    image_width = require_integer(image.get("Width"), "Image.Width")
    image_height = require_integer(image.get("Height"), "Image.Height")
    if image_width <= 0 or image_height <= 0:
        raise ValueError("Image.Width and Image.Height must be positive")

    metres_per_pixel = require_number(map_data.get("MetresPerPixel"), "MetresPerPixel")
    if metres_per_pixel <= 0:
        raise ValueError("MetresPerPixel must be greater than zero")

    crop = require_object(map_data.get("SourceCrop"), "SourceCrop")
    crop_values = {
        key: require_number(crop.get(key), f"SourceCrop.{key}")
        for key in ("X", "Y", "Width", "Height")
    }
    if crop_values["Width"] <= 0 or crop_values["Height"] <= 0:
        raise ValueError("SourceCrop.Width and SourceCrop.Height must be positive")

    playfield = require_object(map_data.get("Playfield"), "Playfield")
    centre = require_point(playfield.get("Centre"), "Playfield.Centre")
    corners = {
        key: require_point(playfield.get(key), f"Playfield.{key}")
        for key in ("TopLeft", "TopRight", "BottomLeft", "BottomRight")
    }

    reference = require_object(map_data.get("Reference"), "Reference")
    points = reference.get("Points")
    if not isinstance(points, list) or len(points) != 4:
        raise ValueError("Reference.Points must contain exactly four points (A-D)")

    formatted_points: list[str] = []
    for index, point_data in enumerate(points):
        field = f"Reference.Points[{index}]"
        point = require_object(point_data, field)
        name = point.get("Name")
        if not isinstance(name, str) or len(name) != 1 or not name.isascii():
            raise ValueError(f"{field}.Name must be a single ASCII character")
        x = require_number(point.get("X"), f"{field}.X")
        y = require_number(point.get("Y"), f"{field}.Y")
        gps = require_point(point.get("Gps"), f"{field}.Gps")
        formatted_points.append(
            "        { " + cpp_char(name) + ", " + cpp_number(x) + ", " +
            cpp_number(y) + ", { " + cpp_number(gps[0]) + ", " +
            cpp_number(gps[1]) + " } }"
        )

    rotation_degrees = require_number(map_data.get("RotationDegrees", 0.0), "RotationDegrees")
    map_identifier = make_identifier(header_path)
    display_name = make_display_name(header_path)
    reference_points_text = ",\n".join(formatted_points)

    return f'''#pragma once

#include "MapConfig.h"

// Generated from a CombatLR map.json file. Do not edit by hand.
// Map name: {display_name}

constexpr MapConfig {map_identifier} =
{{
    {cpp_string(display_name)},
    {version},
    {image_width},
    {image_height},
    {cpp_number(rotation_degrees)},
    {cpp_number(metres_per_pixel)},

    {{ {cpp_number(crop_values["X"])}, {cpp_number(crop_values["Y"])},
      {cpp_number(crop_values["Width"])}, {cpp_number(crop_values["Height"])} }},

    {{
        {{ {cpp_number(centre[0])}, {cpp_number(centre[1])} }},
        {{ {cpp_number(corners["TopLeft"][0])}, {cpp_number(corners["TopLeft"][1])} }},
        {{ {cpp_number(corners["TopRight"][0])}, {cpp_number(corners["TopRight"][1])} }},
        {{ {cpp_number(corners["BottomLeft"][0])}, {cpp_number(corners["BottomLeft"][1])} }},
        {{ {cpp_number(corners["BottomRight"][0])}, {cpp_number(corners["BottomRight"][1])} }}
    }},

    {{
{reference_points_text}
    }}
}};
'''


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Generate a constexpr C++ map header from a CombatLR map.json file."
    )
    parser.add_argument("map_json", type=Path, help="input CombatLR map.json file")
    parser.add_argument("header_file", type=Path, help="output header path, e.g. include/maps/Oldham.h")
    args = parser.parse_args()

    try:
        with args.map_json.open("r", encoding="utf-8") as source:
            map_data = json.load(source)
        map_data = require_object(map_data, "map.json root")

        header_path = args.header_file
        if header_path.suffix.lower() != ".h":
            header_path = header_path.with_suffix(".h")

        generated = generate_header(map_data, header_path)
        header_path.parent.mkdir(parents=True, exist_ok=True)
        with header_path.open("w", encoding="utf-8", newline="\n") as destination:
            destination.write(generated)
        print(f"Generated {header_path} ({make_identifier(header_path)})")
        return 0
    except (OSError, json.JSONDecodeError, ValueError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
