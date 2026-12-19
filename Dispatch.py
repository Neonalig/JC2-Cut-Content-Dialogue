"""Restore unused government and military dispatch radio in rico_voiceover.bin."""

from struct import pack, unpack_from

VOICEOVER = "rico_voiceover.bin"
VOICEOVER_ENTRY = (0x3BD4ACFE, "0d552d2662bb421fd7421790dc85760a1f8f9ffac4085338c805d4509824d5d7")

# Property keys read by the vocals loader at 0x598DB0.
EVENT_NAME, EVENT_ID, PRE_DELAY = 0x0D8086B0, 0x6A9DFD76, 0xBBE0B233
COOLDOWN_MIN, COOLDOWN_MAX, PROBABILITY, VARIATIONS = 0xCBD36523, 0xE089F812, 0xD8A03DB0, 0x1F1D50E6
PLAYS, PRIORITY, SOUND_CUE, FLAG_10, RADIO, CHANNEL, UNUSED = (
    0x10CB67BA, 0x43676E89, 0x56FD9654, 0x808D43CF, 0x8D79E6C7, 0xC6396773, 0x3AAAC82B)
ROOT, EVENTS = 0xD960242C, 0x71AA1827

F = "combat_govdispatch_f_xx_"
M = "combat_govdispatch_m_xx_"
MIL = "combat_mildispatch_m_xx_"
GRUNT = "combat_govgrunt1_m_xx_"

# Lines added to stock event pools.
STOCK_ADDITIONS = {
    "gsy.heatChange.noneCombat": [M + n for n in ("32", "34", "35", "36")],
    "gsy.heatChange.undetectedCombat": [F + "22", F + "23"],
    "heat.level.3": [GRUNT + n for n in ("17", "19", "24")],
    "heat.helicopter.spawn": [GRUNT + "23"],
}
# The stock air support pool names dispatch replies that have no audio or subtitles.
AIR_SUPPORT = {M + n: F + n for n in ("16", "17", "18", "19")}

ESCALATION = [F + "21", F + "24", M + "33", M + "37"]
MILITARY = [MIL + "02", MIL + "03"]
# The plugin posts BASE_EVENT when heat starts near a military base or Rico enters one with heat.
BASE_EVENT = "military.base"
# Events the game posts that the stock voiceover leaves silent.
# event, id, pre-delay, cooldown min, cooldown max, probability, flag 0x10, lines.
NEW_EVENTS = (
    ("gsy.heatChange.searchCombat", 28, 1.0, 30.0, 120.0, 0.8, 0, [F + "02", F + "04", F + "22", F + "23"]),
    ("gsy.heatChange.combatSearch", 29, 1.0, 30.0, 120.0, 0.75, 0, [F + "07", F + "08", F + "09", MIL + "01"]),
    ("gsy.heatChange.searchNone", 30, 2.0, 60.0, 300.0, 0.8, 0, [F + "10", F + "11", F + "12"]),
    ("heat.level.2", 31, 1.5, 30.0, 120.0, 1.0, 1, ESCALATION),
    ("heat.level.4", 32, 1.5, 30.0, 120.0, 1.0, 1, MILITARY + ESCALATION),
    ("heat.level.5", 33, 1.5, 30.0, 120.0, 1.0, 1, MILITARY + ESCALATION),
    ("ply.heat.increased", 34, 2.0, 10.0, 60.0, 1.0, 0, [F + "20"]),
    (BASE_EVENT, 35, 1.5, 60.0, 240.0, 1.0, 1, MILITARY + [GRUNT + n for n in ("11", "25", "26", "27", "28", "29")]),
)

def elite(faction, numbers):
    return [f"combat_{faction}elite1_m_xx_{n:02}" for n in numbers]


# The plugin posts faction.<name>.<report> while that faction is hostile to Rico. Faction heat index N is the fN voice.
FACTIONS = (("roaches", "f1"), ("ularboys", "f2"), ("reapers", "f3"))
FACTION_REPORTS = ("combat", "search", "lost")
# report: pre-delay, cooldown min, cooldown max, probability.
FACTION_TIMING = {"combat": (0.5, 30.0, 120.0, 1.0), "search": (1.0, 30.0, 120.0, 0.8), "lost": (1.5, 60.0, 300.0, 1.0)}
FACTION_LINES = {
    "roaches": {"combat": elite("f1", range(7, 13)), "search": elite("f1", (4, 5, 6)), "lost": elite("f1", (1, 2, 3))},
    "ularboys": {"combat": elite("f2", range(7, 13)), "search": elite("f2", (1, 2, 3)), "lost": elite("f2", (4, 5, 6))},
    "reapers": {"combat": elite("f3", range(7, 13)), "search": elite("f3", (1, 2, 3)), "lost": elite("f3", (4, 5, 6))},
}
FACTION_EVENTS = tuple(
    (f"faction.{name}.{report}", 36 + 3 * index + FACTION_REPORTS.index(report), *FACTION_TIMING[report], 1,
     FACTION_LINES[name][report])
    for index, (name, _) in enumerate(FACTIONS) for report in FACTION_REPORTS)

STOCK_IDS = {"gsy.heatChange.noneCombat": 1, "heat.level.3": 2, "heat.helicopter.spawn": 3, "gsy.heatChange.undetectedCombat": 27}


def hashlittle(data, initval=0):
    """Bob Jenkins lookup3 hashlittle, used for property keys."""
    def rot(x, k):
        return ((x << k) | (x >> (32 - k))) & 0xFFFFFFFF
    mask = 0xFFFFFFFF
    length = len(data)
    a = b = c = (0xDEADBEEF + length + initval) & mask
    i = 0
    while length > 12:
        a = (a + int.from_bytes(data[i:i + 4], "little")) & mask
        b = (b + int.from_bytes(data[i + 4:i + 8], "little")) & mask
        c = (c + int.from_bytes(data[i + 8:i + 12], "little")) & mask
        a = (a - c) & mask; a ^= rot(c, 4); c = (c + b) & mask
        b = (b - a) & mask; b ^= rot(a, 6); a = (a + c) & mask
        c = (c - b) & mask; c ^= rot(b, 8); b = (b + a) & mask
        a = (a - c) & mask; a ^= rot(c, 16); c = (c + b) & mask
        b = (b - a) & mask; b ^= rot(a, 19); a = (a + c) & mask
        c = (c - b) & mask; c ^= rot(b, 4); b = (b + a) & mask
        length -= 12
        i += 12
    if length == 0:
        return c
    tail = data[i:] + b"\0" * 12
    a = (a + int.from_bytes(tail[0:4], "little")) & mask
    b = (b + int.from_bytes(tail[4:8], "little")) & mask
    c = (c + int.from_bytes(tail[8:12], "little")) & mask
    c ^= b; c = (c - rot(b, 14)) & mask
    a ^= c; a = (a - rot(c, 11)) & mask
    b ^= a; b = (b - rot(a, 25)) & mask
    c ^= b; c = (c - rot(b, 16)) & mask
    a ^= c; a = (a - rot(c, 4)) & mask
    b ^= a; b = (b - rot(a, 14)) & mask
    c ^= b; c = (c - rot(b, 24)) & mask
    return c


class Node:
    """A property node. Sections keep their file order so unchanged nodes serialize byte for byte."""

    def __init__(self, sections=None):
        self.sections = sections if sections is not None else []

    def section(self, kind):
        for section_kind, entries in self.sections:
            if section_kind == kind:
                return entries
        entries = {}
        self.sections.insert(0 if kind == 4 else len(self.sections), (kind, entries))
        return entries

    @property
    def children(self):
        return self.section(4)

    @property
    def values(self):
        return self.section(5)


def parse(data, position=0):
    node = Node()
    count = data[position]
    position += 1
    for _ in range(count):
        kind, entries = unpack_from("<HH", data, position)
        position += 4
        if kind not in (4, 5):
            raise ValueError("Unexpected property section")
        section = {}
        for _ in range(entries):
            key = unpack_from("<I", data, position)[0]
            position += 4
            if kind == 4:
                section[key], position = parse(data, position)
                continue
            value_type = data[position]
            if value_type == 1:
                section[key] = ("int", unpack_from("<i", data, position + 1)[0])
                position += 5
            elif value_type == 2:
                section[key] = ("float", data[position + 1:position + 5])
                position += 5
            elif value_type == 3:
                size = unpack_from("<H", data, position + 1)[0]
                section[key] = ("str", data[position + 3:position + 3 + size].decode("ascii"))
                position += 3 + size
            else:
                raise ValueError("Unexpected property value type")
        node.sections.append((kind, section))
    return node, position


def serialize(node):
    output = bytearray([len(node.sections)])
    for kind, entries in node.sections:
        output += pack("<HH", kind, len(entries))
        for key, value in entries.items():
            output += pack("<I", key)
            if kind == 4:
                output += serialize(value)
                continue
            value_type, content = value
            if value_type == "int":
                output += b"\x01" + pack("<i", content)
            elif value_type == "float":
                output += b"\x02" + (content if isinstance(content, bytes) else pack("<f", content))
            else:
                encoded = content.encode("ascii")
                output += b"\x03" + pack("<H", len(encoded)) + encoded
    return bytes(output)


def variation(cue, flag):
    values = {PLAYS: ("int", -1), UNUSED: ("int", 0), PRIORITY: ("int", 0), SOUND_CUE: ("str", cue),
              FLAG_10: ("int", flag), RADIO: ("int", 1), CHANNEL: ("int", 1)}
    return Node([(5, dict(sorted(values.items())))])


def event(name, ident, pre_delay, low, high, probability, flag, lines):
    pool = Node([(4, {hashlittle(cue.encode()): variation(cue, flag) for cue in sorted(lines)})])
    values = {EVENT_NAME: ("str", name), EVENT_ID: ("int", ident), PRE_DELAY: ("float", pre_delay),
              COOLDOWN_MIN: ("float", low), COOLDOWN_MAX: ("float", high), PROBABILITY: ("float", probability)}
    return Node([(4, {VARIATIONS: pool}), (5, dict(sorted(values.items())))])


def events(root):
    return root.children[ROOT].children[EVENTS].children


def by_name(entries):
    named = {}
    for key, node in entries.items():
        name = node.values[EVENT_NAME][1]
        if name in named:
            raise ValueError(f"Duplicate vocal event {name}")
        named[name] = node
    return named


def cue_of(node):
    return node.values[SOUND_CUE][1]


def repair_air_support(named, require_voice):
    pool = named["heat.helicopter.spawn"].children[VARIATIONS].children
    repaired = {}
    for key, node in pool.items():
        cue = cue_of(node)
        if cue in AIR_SUPPORT:
            cue = AIR_SUPPORT[cue]
            require_voice(cue.encode())
            node.values[SOUND_CUE] = ("str", cue)
            key = hashlittle(cue.encode())
        repaired[key] = node
    if sum(cue_of(node) in AIR_SUPPORT.values() for node in repaired.values()) != len(AIR_SUPPORT):
        raise ValueError("Expected the four stock air support replies")
    named["heat.helicopter.spawn"].children[VARIATIONS].sections[0] = (4, dict(sorted(repaired.items())))


def restore(stock, require_voice, dispatch):
    """Return rico_voiceover.bin with the faction voices, and the restored dispatch lines when dispatch is set."""
    root, end = parse(stock)
    if end != len(stock) or serialize(root) != stock:
        raise ValueError("rico_voiceover.bin does not round-trip")
    entries = events(root)
    named = by_name(entries)
    ids = {node.values[EVENT_ID][1] for node in entries.values()}
    for name, ident in STOCK_IDS.items():
        if named[name].values[EVENT_ID][1] != ident:
            raise ValueError(f"Unexpected stock vocal event ID for {name}")
    additions = STOCK_ADDITIONS if dispatch else {}
    for name, lines in additions.items():
        pool = named[name].children[VARIATIONS].children
        template = next(iter(pool.values()))
        for cue in lines:
            require_voice(cue.encode())
            key = hashlittle(cue.encode())
            if key in pool:
                raise ValueError(f"{cue} is already in {name}")
            values = dict(template.values)
            values[SOUND_CUE] = ("str", cue)
            pool[key] = Node([(5, values)])
        named[name].children[VARIATIONS].sections[0] = (4, dict(sorted(pool.items())))
    if dispatch:
        repair_air_support(named, require_voice)
    for name, ident, pre_delay, low, high, probability, flag, lines in (NEW_EVENTS if dispatch else ()) + FACTION_EVENTS:
        if name in named or ident in ids:
            raise ValueError(f"Vocal event {name} or ID {ident} already exists")
        for cue in lines:
            require_voice(cue.encode())
        entries[hashlittle(name.encode())] = event(name, ident, pre_delay, low, high, probability, flag, lines)
    root.children[ROOT].children[EVENTS].sections[0] = (4, dict(sorted(entries.items())))
    return serialize(root)


def mapping(data):
    """Return each event's cues in data, for the events this module touches."""
    root, _ = parse(data)
    named = by_name(events(root))
    names = [*STOCK_ADDITIONS, *(event[0] for event in NEW_EVENTS + FACTION_EVENTS)]
    return {name: sorted(cue_of(line) for line in named[name].children[VARIATIONS].children.values())
            for name in names if name in named}


def check(condition, message):
    if not condition:
        raise ValueError(f"Unexpected dispatch mapping: {message}")


def verify(stock, restored, dispatch):
    """Check restored adds exactly the planned lines and leaves other events untouched."""
    before, after = mapping(stock), mapping(restored)
    planned = FACTION_EVENTS
    touched = set()
    if dispatch:
        for name, lines in STOCK_ADDITIONS.items():
            if name != "heat.helicopter.spawn":
                check(after[name] == sorted(before[name] + lines), name)
        heli = [AIR_SUPPORT.get(cue, cue) for cue in before["heat.helicopter.spawn"]]
        check(after["heat.helicopter.spawn"] == sorted(heli + STOCK_ADDITIONS["heat.helicopter.spawn"]), "air support")
        planned = NEW_EVENTS + FACTION_EVENTS
        touched = set(STOCK_ADDITIONS)
    for name, _, _, _, _, _, _, lines in planned:
        check(name not in before and after[name] == sorted(lines), name)
    root, _ = parse(stock)
    stock_events = {key: serialize(node) for key, node in events(root).items()}
    root, _ = parse(restored)
    changed = {node.values[EVENT_NAME][1] for key, node in events(root).items()
               if stock_events.get(key) != serialize(node)}
    check(changed == touched | {event[0] for event in planned}, changed)
