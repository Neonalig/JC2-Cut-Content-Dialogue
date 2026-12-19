"""Build Cut Content Dialogue deltas from an installed Steam game."""

import argparse
import runpy
from hashlib import sha256
from pathlib import Path
import re
from struct import iter_unpack, pack, unpack
import xml.etree.ElementTree as xml
from zipfile import ZIP_DEFLATED, ZipFile
import zlib

import Dispatch


ROOT = Path(__file__).resolve().parent
TITLE = "Cut Content Dialogue"
VERSION = "0.6.3"
DESCRIPTION = "Restore unused civilian stunt and street reactions, faction pickup introductions and dispatch radio."
SOUND_MAP = "soundeventmap.bin"
DIALOGUE_LOOKUP = "dialog_mission_specific_lookup.bin"
ENTRIES = {
    SOUND_MAP: (0x460F4B8C, "17e0466b2b52d57f09350883d4d33f5899a86525f8787e01eac295c9b1eb843e"),
    DIALOGUE_LOOKUP: (0x1102795B, "ec2e2b25297455b2167aac3643fb2776a16cd9eddccc5101b39dba3d7ee0e58e"),
    "geo.cbb.eez": (0x307A415F, "25255ee50e58c73100d7c11c25addea99b8d617d13156f3faaf8a90f4e0ba062"),
    "geo.cdd.eez": (0xD387DBB2, "813b8d8a1689edacee57f7de775f071fdefb86def21471d0f8a4f151ca999504"),
    "geo.csk.eez": (0x5729BDB9, "66086f29f01a97be0df84168f37d5ea98c670ec4d09616ac2363444cdff13e3a"),
    Dispatch.VOICEOVER: Dispatch.VOICEOVER_ENTRY,
}
STUNT_RECORD = re.compile(
    rb"\x03\x51\x41\x8e\x03(..)(RicoStunt(Roof|Boat)(\d+))"
    rb"\x03\xc8\x6e\xca\x03(..)(wsim_(?:female[12]_f|male[12]_m)_\d{3})",
    re.DOTALL,
)
LOOKUP_NAME = b"\x5e\x4f\xa7\xa6\x03"
INTRODUCTIONS = {
    "geo.cbb.eez": b"cbb_sloth_m_xx_06",
    "geo.cdd.eez": b"cdd_sloth_m_xx_06",
    "geo.csk.eez": b"csk_sloth_m_xx_06",
}
ENHANCED_PICKUPS = {
    "geo.cbb.eez": "1f873a9e72de88c62d91c2f44f7319abed9de1c6d44d8514a63f05ff4b7e05dc",
    "geo.cdd.eez": "ac9d4e5323ffff89ad9959a396f692fa1e296676e1b3b69d32f5b8edbfe42816",
    "geo.csk.eez": "c7ae316ff53b5f806f11f361c5c1698d83a34ee02311d947414e34aa3da3eecc",
}
PROFILES = (
    ("Stock Reactions", "Use the stock civilian reactions.", ()),
    ("Roof Stunts", "Add unused civilian reactions while riding on car roofs.", (b"Roof",)),
    ("Boat Stunts", "Add unused civilian reactions while riding on boats.", (b"Boat",)),
    ("Roof and Boat Stunts", "Add both roof and boat stunt reactions to the stock voice pools.", (b"Roof", b"Boat")),
)


STREET = {
    b"Traffic": {
        b"Stolen_Car": {b"female1_f": {149: 143}, b"male1_m": {153: 143, 149: 148},
                         b"male2_m": {147: 148}},
        b"CivilianEvadeCar": {b"female1_f": {40: 45}, b"female2_f": {38: 42},
                               b"male1_m": {44: 42, 99: 45, 47: 49}, b"male2_m": {48: 49}},
        b"AnnoyedRunOver": {b"male1_m": {203: 201}, b"male2_m": {202: 201}},
    },
    b"Contact": {
        b"AnnoyedPush": {b"female1_f": {58: 59}, b"female2_f": {53: 51, 54: 49, 55: 59},
                          b"male1_m": {196: 51, 199: 52, 198: 56, 200: 59}, b"male2_m": {53: 51, 57: 52}},
        b"Grappled": {b"male1_m": {229: 227}},
    },
}
STREET_RECORD = re.compile(
    rb"\x03\x51\x41\x8e\x03(..)((Stolen_Car|CivilianEvadeCar|AnnoyedRunOver|AnnoyedPush|Grappled)\d+)"
    rb"\x03\xc8\x6e\xca\x03(..)(wsim_(female[12]_f|male[12]_m)_\d{2,3})", re.DOTALL)


def street_lines(data, lookup, groups):
    rules = {event: voices for group in groups for event, voices in STREET[group].items()}
    expected = {(event, voice, old) for event, voices in rules.items()
                for voice, pairs in voices.items() for old in pairs}
    remaining = expected.copy()

    def replace(match):
        event_size, event, kind, length, clip, voice = match.groups()
        size = unpack("<H", length)[0]
        key = kind, voice, int(clip[:size].rsplit(b"_", 1)[1])
        if key not in remaining:
            return match[0]
        if unpack("<H", event_size)[0] != len(event) or size > len(clip):
            raise ValueError("Malformed civilian voice record")
        new = b"wsim_" + voice + b"_" + str(rules[kind][voice][key[2]]).encode()
        require_voice(lookup, new)
        if new in data:
            raise ValueError(f"Expected an unused civilian clip: {new!r}")
        remaining.remove(key)
        return match[0][:-len(clip)-2] + pack("<H", len(new)) + new + clip[size:]

    result = STREET_RECORD.sub(replace, data)
    if remaining:
        raise ValueError(f"Missing stock civilian events: {remaining}")
    return result, len(expected)


def read_archive(game, name):
    key, digest = ENTRIES[name]
    table_path = game / "archives_win32/pc0.tab"
    table = table_path.read_bytes()
    if not table.startswith(b"\0\x08\0\0") or (len(table) - 4) % 12:
        raise ValueError("Expected the Steam PC archive table")
    entries = [(offset, length) for ident, offset, length in iter_unpack("<III", table[4:]) if ident == key]
    if len(entries) != 1:
        raise ValueError(f"Expected one stock {name}")
    offset, length = entries[0]
    if not 0 < length < 1024 * 1024:
        raise ValueError(f"Unexpected size for {name}")
    with table_path.with_suffix(".arc").open("rb") as archive:
        archive.seek(offset)
        data = archive.read(length)
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"{name} differs from the supported Steam copy")
    return data


def require_voice(lookup, name):
    record = LOOKUP_NAME + pack("<H", len(name)) + name
    if lookup.count(record) != 1:
        raise ValueError(f"Expected a unique stock audio lookup for {name!r}")


def replace_stunt_lines(original, lookup, stunts):
    restored = set()
    counts = {kind: 0 for kind in stunts}

    def replace(match):
        event_length, event, kind, event_slot, voice_length, voice = match.groups()
        if unpack("<H", event_length)[0] != len(event) or unpack("<H", voice_length)[0] != len(voice):
            raise ValueError("Unexpected stunt reaction record length")
        slot = int(event_slot)
        if kind not in stunts or slot % 2:
            return match[0]
        prefix, _ = voice.rsplit(b"_", 1)
        new_voice = prefix + b"_" + str(61 + (slot - 7) % 9).encode("ascii")
        require_voice(lookup, new_voice)
        counts[kind] += 1
        restored.add(new_voice)
        return match[0][:-len(voice) - 2] + pack("<H", len(new_voice)) + new_voice

    result = STUNT_RECORD.sub(replace, original)
    expected = {b"Roof": 12, b"Boat": 14}
    if counts != {kind: expected[kind] for kind in stunts}:
        raise ValueError(f"Unexpected number of restored reactions: {counts}")
    return result, restored


def restore_introduction(original, lookup, clip):
    require_voice(lookup, clip)
    decoded = zlib.decompress(original)
    # CDialogue1 stores the name in a null-terminated, padded PCBB string field.
    stock = b"combat_rico_m_26\0\xdd"
    replacement = clip + b"\0"
    if len(stock) != len(replacement) or decoded.count(stock) != 1:
        raise ValueError("Expected one stock pickup introduction and its padding")
    return zlib.compress(decoded.replace(stock, replacement), 1)


def enhanced_introduction_edits(clip):
    stock = b"combat_rico_m_26"
    binary = b"\xff\xff\xff\xff\x03\0\0\0\x14\x02\0\0" + stock + b"\0\0"
    markup = b'\t\t<value name="cue_name" type="string">' + stock + b"</value>\r\n"
    return ((binary, binary[:-len(stock) - 2] + clip + b"\0"),
            (markup, markup[1:].replace(stock, clip)))


def restore_enhanced_introduction(path, lookup, clip):
    require_voice(lookup, clip)
    original = path.read_bytes()
    if sha256(original).hexdigest() != ENHANCED_PICKUPS[path.name]:
        raise ValueError(f"{path.name} differs from the supported Enhanced Edition copy")

    edits = enhanced_introduction_edits(clip)
    updated = original
    for before, after in edits:
        if len(before) != len(after) or updated.count(before) != 1:
            raise ValueError(f"Expected one Enhanced Edition pickup dialogue record in {path.name}")
        updated = updated.replace(before, after)
    return updated


def selections():
    for index in range(len(PROFILES)):
        for traffic in range(2):
            for contact in range(2):
                if index or traffic or contact:
                    yield index, traffic, contact


def installer(enhanced):
    cover = "fomod\\cover.png"
    config = xml.Element("config")
    required = xml.SubElement(config, "requiredInstallFiles")
    xml.SubElement(required, "file", source="JC2CutContentDialogue-Install.md")
    steps = xml.SubElement(config, "installSteps", order="Explicit")
    page = xml.SubElement(steps, "installStep", name="Dialogue")
    groups = xml.SubElement(page, "optionalFileGroups", order="Explicit")
    group = xml.SubElement(groups, "group", name="Civilian Reactions", type="SelectExactlyOne")
    plugins = xml.SubElement(group, "plugins", order="Explicit")
    for index, (name, description, stunts) in enumerate(PROFILES):
        plugin = xml.SubElement(plugins, "plugin", name=name)
        xml.SubElement(plugin, "description").text = description
        xml.SubElement(plugin, "image", path=cover)
        flags = xml.SubElement(plugin, "conditionFlags")
        xml.SubElement(flags, "flag", name="Stunts").text = str(index)
        descriptor = xml.SubElement(plugin, "typeDescriptor")
        xml.SubElement(descriptor, "type", name="Recommended" if index == 3 else "Optional")

    for flag, title, text in (("Traffic", "Traffic Reactions", "car thefts, near misses and collisions"),
                              ("Contact", "Contact Reactions", "shoves and grapples")):
        group = xml.SubElement(groups, "group", name=title, type="SelectExactlyOne")
        choices = xml.SubElement(group, "plugins", order="Explicit")
        for on in (0, 1):
            choice = xml.SubElement(choices, "plugin", name="Restored Lines" if on else "Stock Lines")
            xml.SubElement(choice, "description").text = ("Restore unused" if on else "Keep existing") + " reactions to " + text + "."
            xml.SubElement(choice, "image", path=cover)
            xml.SubElement(xml.SubElement(choice, "conditionFlags"), "flag", name=flag).text = str(on)
            xml.SubElement(xml.SubElement(choice, "typeDescriptor"), "type", name="Recommended" if on else "Optional")
    group = xml.SubElement(groups, "group", name="Faction Pickups", type="SelectExactlyOne")
    plugins = xml.SubElement(group, "plugins", order="Explicit")
    pickup_profiles = [("Vanilla Pickups", "Pickups", "the original pickup assets")]
    if enhanced:
        pickup_profiles.append(("Enhanced Edition Pickups", "EnhancedPickups", "the Enhanced Edition pickup assets"))
    for label, folder, assets in pickup_profiles:
        introductions = xml.SubElement(plugins, "plugin", name=label)
        xml.SubElement(introductions, "description").text = f"Restore Sloth Demon introductions using {assets}."
        xml.SubElement(introductions, "image", path=cover)
        files = xml.SubElement(introductions, "files")
        for name in INTRODUCTIONS:
            xml.SubElement(files, "file", source=f"Options\\{folder}\\{name}", destination=f"dropzone\\{name}")
        xml.SubElement(xml.SubElement(introductions, "typeDescriptor"), "type",
                       name="Recommended" if folder == pickup_profiles[-1][1] else "Optional")
    stock = xml.SubElement(plugins, "plugin", name="Keep Current Pickups")
    xml.SubElement(stock, "description").text = "Keep the pickup assets already installed."
    xml.SubElement(stock, "image", path=cover)
    xml.SubElement(xml.SubElement(stock, "typeDescriptor"), "type", name="Optional")

    patterns = xml.SubElement(xml.SubElement(config, "conditionalFileInstalls"), "patterns")
    for index, traffic, contact in selections():
        pattern = xml.SubElement(patterns, "pattern")
        deps = xml.SubElement(pattern, "dependencies", operator="And")
        for key, value in (("Stunts", index), ("Traffic", traffic), ("Contact", contact)):
            xml.SubElement(deps, "flagDependency", flag=key, value=str(value))
        xml.SubElement(xml.SubElement(pattern, "files"), "file",
                       source=f"Options\\{index}-{traffic}-{contact}\\{SOUND_MAP}", destination=f"dropzone\\{SOUND_MAP}")

    package = runpy.run_path(str(ROOT.parent / "Vortex Extension/tools/asset_fomod.py"))["package"]
    return package(config, TITLE, "Neonalig", VERSION, DESCRIPTION, "Audio", cover,
                   {"Stock Reactions", "Stock Lines", "Keep Current Pickups"})


def build_plugin(stage):
    """Build, test and stage the military base and faction ASI with CMake."""
    import subprocess
    header = (ROOT / "src/Dispatch.h").read_text(encoding="utf-8")
    names = ", ".join(f'"{name}"' for name, _ in Dispatch.FACTIONS)
    if f"kFactions[]{{nullptr, {names}}}" not in header:
        raise ValueError("src/Dispatch.h faction names differ from Dispatch.FACTIONS")
    binary = ROOT / "build/vortex-release"
    subprocess.run(["cmake", "-S", str(ROOT), "-B", str(binary), "-A", "Win32", "-DCMAKE_CONFIGURATION_TYPES=Release",
                    "-DBUILD_TESTING=ON", f"-DJC2_DIALOGUE_VERSION={VERSION}", f"-DJC2_BASE_EVENT={Dispatch.BASE_EVENT}"],
                   check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["cmake", "--build", str(binary), "--config", "Release", "--", "/m:1", "/nr:false"],
                   check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["ctest", "--test-dir", str(binary), "-C", "Release", "--output-on-failure"],
                   check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["cmake", "--install", str(binary), "--config", "Release", "--prefix", str(stage)],
                   check=True, stdout=subprocess.DEVNULL)


def build(game):
    import json
    import tempfile
    import subprocess
    sys_path = ROOT.parent / "Vortex Extension/tools"
    import sys
    sys.path.insert(0, str(sys_path))
    from stage_asset_deltas import patch, source, stage_manifest, stage_descriptor, compatible_loose

    mod, stem = "jc2.cut-content-dialogue", "JC2CutContentDialogue"
    output = ROOT / "releases" / f"JC2-Cut-Content-Dialogue-{VERSION}.zip"
    output.parent.mkdir(exist_ok=True)
    (ROOT / "build").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as temporary:
        stage = Path(temporary) / "stage"
        folder = stage / "JC2AssetComposition/mods" / mod
        folder.mkdir(parents=True)
        stock = read_archive(game, SOUND_MAP)
        lookup = read_archive(game, DIALOGUE_LOOKUP)
        voiceover = read_archive(game, Dispatch.VOICEOVER)
        dispatch = {}
        for enabled in (0, 1):
            restored = Dispatch.restore(voiceover, lambda cue: require_voice(lookup, cue), enabled)
            Dispatch.verify(voiceover, restored, enabled)
            dispatch[enabled] = patch(folder, Dispatch.VOICEOVER, [source(ENTRIES[Dispatch.VOICEOVER][0])],
                                      voiceover, restored)
        pickups = []
        for name, clip in INTRODUCTIONS.items():
            base = read_archive(game, name)
            entries = patch(folder, name, [source(ENTRIES[name][0], True)],
                            zlib.decompress(base), zlib.decompress(restore_introduction(base, lookup, clip)), True)
            pickups += compatible_loose(entries, ENHANCED_PICKUPS[name], enhanced_introduction_edits(clip))
        variants = {}
        for index, traffic, contact in [(0, 0, 0), *selections()]:
            _, _, stunts = PROFILES[index]
            data, _ = replace_stunt_lines(stock, lookup, stunts)
            data, _ = street_lines(data, lookup, [group for group, on in zip(STREET, (traffic, contact)) if on])
            reactions = patch(folder, SOUND_MAP, [source(ENTRIES[SOUND_MAP][0])], stock, data)
            for introduction in (0, 1):
                for escalation in (0, 1):
                    variants[f"{contact}{escalation}{introduction}{traffic}{index}"] = (
                        reactions + (pickups if introduction else []) + dispatch[escalation])
        stage_manifest(stage, mod, variants,
                       {"Contact": True, "Escalation": True, "Introductions": True, "Traffic": True},
                       {"Stunts": [0, 1, 2, 3]}, {"Stunts": 3}, stem)
        def toggles(stock, restored):
            return [(0, "Disabled", stock), (1, "Enabled", restored)]
        stage_descriptor(stage, mod, TITLE, stem, VERSION, "0.9.8", [
            ("Stunts", "Stunt Reactions", "Choose which unused civilian stunt dialogue joins the original voice pools.", 3,
             [(i, profile[0], profile[1]) for i, profile in enumerate(PROFILES)]),
            ("Traffic", "Traffic Reactions", "Choose whether to restore civilian dialogue for traffic incidents.", 1, toggles("Keep the retail traffic lines.", "Restore 12 unused clips for thefts, near misses and collisions.")),
            ("Contact", "Contact Reactions", "Choose how civilians react when pushed or grappled.", 1, toggles("Keep the retail contact lines.", "Restore 11 unused push and grapple reaction clips.")),
            ("Introductions", "Faction Introductions", "Choose whether first-time faction item pickups include the restored explanation.", 1, toggles("Keep the original pickup dialogue.", "Play Sloth Demon explanations for black boxes, drug drops and ancestral skulls.")),
            ("Escalation", "Dispatch Radio", "Choose whether government dispatch, military dispatch and soldiers use their unused radio lines.", 1, toggles("Keep the retail radio lines.", "Restore 34 unused radio lines for sightings, escalation, lost contact, called-off searches, air support, security increases and base alerts."), {"group": "Dispatch Radio"}),
            ("Military", "Military Bases", "Choose whether bases radio an alert when heat starts near them or Rico enters one with heat.", 1, toggles("Keep bases silent.", "Play military dispatch and base soldier alerts. Needs Dispatch Radio."), {"apply": "immediate", "group": "Dispatch Radio"}),
            ("Factions", "Faction Voices", "Choose whether Roaches, Ular Boys and Reapers elites shout when their faction fights Rico.", 1, toggles("Keep faction elites silent.", "Restore 36 unused elite lines for attacks, searches and giving up."), {"apply": "immediate", "group": "Dispatch Radio"}),
            ("Logging", "Diagnostic Logging", "Record military base alerts and faction heat changes in JC2CutContentDialogue.log.", 0, toggles("Keep diagnostic logging off.", "Record base alerts and faction voices."), {"apply": "immediate", "group": "Diagnostics"})])
        descriptor_path = stage / "JC2AssetComposition/mods" / (mod + ".jc2settings.json")
        descriptor = json.loads(descriptor_path.read_text(encoding="utf-8"))
        descriptor["asi"] = stem + ".asi"
        descriptor_path.write_text(json.dumps(descriptor, indent=2) + "\n", encoding="utf-8")
        build_plugin(stage)
        package = Path(temporary) / "package"
        subprocess.run(["node", str(sys_path / "fomod.js"), "--assets", str(ROOT), str(stage), str(package),
                        "JC2-Cut-Content-Dialogue", VERSION], check=True)
        with ZipFile(output, "w", ZIP_DEFLATED) as archive:
            for file in package.rglob("*"):
                if file.is_file():
                    archive.write(file, file.relative_to(package).as_posix())
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game", required=True, type=Path, help="Just Cause 2 installation directory")
    args = parser.parse_args()
    print(build(args.game))
