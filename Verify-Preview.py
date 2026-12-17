"""Verify every reaction profile and the installer mappings against the Steam event table."""
from pathlib import Path
import re
import runpy
from struct import unpack_from
import sys
from xml.etree import ElementTree
from zipfile import ZipFile

builder = runpy.run_path(str(Path(__file__).with_name("Build-Dialogue.py")))


def reactions(data):
    found = []
    for match in re.finditer(rb"\x03QA\x8e\x03", data):
        start = match.end() + 2
        end = start + unpack_from("<H", data, start - 2)[0]
        if data[end:end + 5] != b"\x03\xc8\x6e\xca\x03":
            continue
        size = unpack_from("<H", data, end + 5)[0]
        found.append((data[start:end], data[end + 7:end + 7 + size]))
    return found


game = Path(sys.argv[1])
original = builder["read_archive"](game, builder["SOUND_MAP"])
lookup = builder["read_archive"](game, builder["DIALOGUE_LOOKUP"])
records = reactions(original)
with ZipFile(sys.argv[2]) as archive:
    assert archive.testzip() is None
    assert archive.read("fomod/ModuleConfig.xml").startswith(b"<config ")
    assert archive.read("fomod/info.xml").startswith(b"<fomod>")
    config = ElementTree.fromstring(archive.read("fomod/ModuleConfig.xml"))
    assert config.get("{http://www.w3.org/2001/XMLSchema-instance}noNamespaceSchemaLocation") == (
        "http://qconsulting.ca/fo3/ModConfig5.0.xsd")
    paths = {}
    for node in config.findall(".//pattern"):
        flags = {item.get("flag"): int(item.get("value")) for item in node.findall("dependencies/flagDependency")}
        key = flags["Stunts"], flags["Traffic"], flags["Contact"]
        item = node.find("files/file")
        assert item.get("destination") == r"dropzone\soundeventmap.bin" and key not in paths
        paths[key] = item.get("source").replace("\\", "/")
    assert set(paths) == set(builder["selections"]()) and len(paths) == 15
    for (stunts, traffic, contact), path in paths.items():
        modified = archive.read(path)
        pairs = []
        for (event, old), (name, new) in zip(records, reactions(modified), strict=True):
            assert name == event
            if old == new:
                continue
            assert old.rsplit(b"_", 1)[0] == new.rsplit(b"_", 1)[0]
            builder["require_voice"](lookup, new)
            kind = event.rstrip(b"0123456789")
            assert ((kind == b"RicoStuntRoof" and stunts & 1) or
                    (kind == b"RicoStuntBoat" and stunts & 2) or
                    (kind in builder["STREET"][b"Traffic"] and traffic) or
                    (kind in builder["STREET"][b"Contact"] and contact))
            pairs.append((old, new))
        assert len(pairs) == (12 if stunts & 1 else 0) + (14 if stunts & 2 else 0) + 12 * traffic + 11 * contact
        assert len(modified) == len(original) + sum(len(new) - len(old) for old, new in pairs)
    for entry in config.findall(".//files/file"):
        assert entry.get("source").replace("\\", "/") in archive.namelist()
print("Verified 15 custom reaction maps and the unmodified stock selection.")
