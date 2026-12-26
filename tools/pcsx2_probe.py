#!/usr/bin/env python3
"""Look into the running game: read and change its memory in PCSX2, go to any level, and print the game's own debug
messages. For PAL v2.00 (SCES_509.16), NTSC-U (SCUS_971.99) and NTSC-J (SCPS_150.37); it finds out which one runs. How
to use it: docs/game/testing_in_game.md.

    python3 tools/pcsx2_probe.py status
    python3 tools/pcsx2_probe.py read 0x15EE98 [COUNT] [--type u8|s16|u32|s32|f32]
    python3 tools/pcsx2_probe.py write 0x15EE98 100000 [--type ...]
    python3 tools/pcsx2_probe.py watch 0x13F4D0 3 --type f32
    python3 tools/pcsx2_probe.py mobys 1051
    python3 tools/pcsx2_probe.py place X Y Z [--seconds 2]
    python3 tools/pcsx2_probe.py level 6
    python3 tools/pcsx2_probe.py log [--level 6]
    python3 tools/pcsx2_probe.py menu
"""
import argparse
import glob
import os
import re
import socket
import struct
import sys
import time

MOBY_SIZE = 0x100
HERO_POS = 0x80  # offsets in the hero
HERO_STATE = 0x2084
HERO_MODE = 0x208C


class Version:
    """Where things are in one version of the game. The NTSC-J data lies where that of PAL v2.00 does."""

    level, game_mode, bolts = 0x15EE84, 0x15F6A8, 0x15EE98
    next_level, skip_frame, exit_requested = 0x15F6A4, 0x15F6BC, 0x15F650
    hero = 0x13F450
    mobys = 0x160058  # address of the array of mobys
    mobys_elsewhere = {level: 0x160098 for level in (0, 5, 14, 16)}

    def __init__(self, name, print_stubs, level_print_stubs, **addresses):
        self.name = name
        # STUB_printf: the executable's, the one of the resident part, and the copy of each level (0 to 18).
        self.print_stubs = print_stubs
        self.level_print_stubs = level_print_stubs
        self.__dict__.update(addresses)


# By the CRC of the executable, as PCSX2 shows it.
VERSIONS = {
    "76f724a3": Version(
        "PAL v2.00", (0x1E9730, 0x124B60),
        (0x1EB3F8, 0x20CF78, 0x1FC1F8, 0x1E4C78, 0x1DDC78, 0x219FF8, 0x202F78, 0x2130F8, 0x1FDD78, 0x20A5F8,
         0x1DE978, 0x21CB78, 0x20DD78, 0x1F6CF8, 0x1FE578, 0x1E49F8, 0x1E9B78, 0x1E8478, 0x1F3FF8)),
    "ce4933d0": Version(
        "NTSC-U v1.00", (0x1E93B0, 0x124A20),
        (0x1EB078, 0x20CC78, 0x1FBEF8, 0x1E4978, 0x1DD978, 0x219C78, 0x202BF8, 0x212DF8, 0x1FDA78, 0x20A378,
         0x1DE678, 0x21C878, 0x20DA78, 0x1F69F8, 0x1FE1F8, 0x1E46F8, 0x1E9878, 0x1E8078, 0x1F3CF8),
        level=0x15ED84, game_mode=0x15F5C4, bolts=0x15ED98, next_level=0x15F5C0, skip_frame=0x15F5D8,
        exit_requested=0x15F570, hero=0x13F350, mobys=0x15FFD8, mobys_elsewhere={}),
    "56a35f77": Version(
        "NTSC-J v1.02", (0x1E9AB0, 0x124B60),
        (0x1EB778, 0x20D2F8, 0x1FC578, 0x1E4FF8, 0x1DE078, 0x21A378, 0x203278, 0x213478, 0x1FE0F8, 0x20A9F8,
         0x1DECF8, 0x21CEF8, 0x20E178, 0x1F7078, 0x1FE8F8, 0x1E4D78, 0x1E9F78, 0x1E87F8, 0x1F4378)),
}

# Memory below the game that stayed zero in our tests.
LOG_BUFFER = 0xE0000  # 256 records of 0x100 bytes: a0 to a7, ra at 0x40, the text of the format at 0x50
LOG_CODE = 0xF0000
LOG_COUNT = 0xF0300
LOG_RECORDS = 256

# PAL v2.00 loses the font of the debug menu at the start. These load it again, from update_debug_menu of each level.
PAL_MENU_UPDATES = (
    0x1F4918, 0x216498, 0x205780, 0x1EE200, 0x1E7200, 0x223580, 0x20C500, 0x21C680, 0x2072A8, 0x213B80,
    0x1E7F00, 0x226100, 0x217308, 0x200280, 0x207B08, 0x1EDF80, 0x1F3100, 0x1F1A00, 0x1FD580)
FONT_LOADER_FROM_STUB = -0x78  # LoadCachedTexture, which the game never calls, is just before STUB_printf
FONT_CODE = 0xF0400
FONT_WANTED = 0xF0500

FORMATS = {"u8": "B", "s16": "h", "u16": "H", "s32": "i", "u32": "I", "f32": "f"}


class Pine:
    """PCSX2's IPC. Turn it on with EnablePINE in PCSX2.ini. It serves one program at a time."""

    def __init__(self, path=None):
        runtime = os.environ.get("XDG_RUNTIME_DIR", "/tmp")
        paths = [path] if path else sorted(glob.glob(f"{runtime}/pcsx2*.sock*") + glob.glob("/tmp/pcsx2*.sock*"))
        if hasattr(socket, "AF_UNIX") and paths:
            self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            self.sock.connect(paths[0])
        else:  # Windows uses TCP
            self.sock = socket.create_connection(("127.0.0.1", 28011), timeout=5)
        self.sock.settimeout(10)

    def _receive(self, size):
        data = b""
        while len(data) < size:
            part = self.sock.recv(size - len(data))
            if not part:
                raise ConnectionError("PCSX2 closed the connection")
            data += part
        return data

    def send(self, commands):
        body = b"".join(commands)
        self.sock.sendall(struct.pack("<I", len(body) + 4) + body)
        size, = struct.unpack("<I", self._receive(4))
        answer = self._receive(size - 4)
        if answer[0]:
            raise RuntimeError("PCSX2 refused the command (is a game running?)")
        return answer[1:]

    def read(self, address, size):
        start = address & ~3
        words = (address - start + size + 3) // 4
        data = b""
        for first in range(0, words, 4000):
            data += self.send([struct.pack("<BI", 2, start + 4 * i) for i in range(first, min(words, first + 4000))])
        return data[address - start:address - start + size]

    def write(self, address, data):
        """Whole words where it can: the game must not see half a value."""
        commands = []
        while data:
            size = 4 if address % 4 == 0 and len(data) >= 4 else 1
            commands.append(struct.pack("<BI", 6 if size == 4 else 4, address) + data[:size])
            address, data = address + size, data[size:]
        self.send(commands)

    def get(self, address, kind="s32", count=1):
        form = f"<{count}{FORMATS[kind]}"
        return struct.unpack(form, self.read(address, struct.calcsize(form)))

    def crc(self):
        return self.send([b"\x0d"])[4:].split(b"\0")[0].decode().lower()

    def put(self, address, value, kind="s32"):
        self.write(address, struct.pack("<" + FORMATS[kind], value))


def logger_code():
    """The code that runs in place of STUB_printf. It may only change registers that a call may change."""
    at_ra, a0, v1, t8, t9 = 31, 4, 3, 24, 25

    def op(code, rs, rt, value):
        return code << 26 | rs << 21 | rt << 16 | (value & 0xFFFF)

    lui, lw, sw, sd, lbu, sb, addiu, andi, beq, bne = 15, 35, 43, 63, 36, 40, 9, 12, 4, 5
    return [
        op(lui, 0, t8, LOG_COUNT >> 16),
        op(lw, t8, t9, LOG_COUNT),
        op(addiu, t9, v1, 1),
        op(sw, t8, v1, LOG_COUNT),
        op(andi, t9, t9, LOG_RECORDS - 1),
        t9 << 16 | t9 << 11 | 8 << 6,  # sll t9, t9, 8
        op(lui, 0, t8, LOG_BUFFER >> 16),
        t8 << 21 | t9 << 16 | t8 << 11 | 0x21,  # addu t8, t8, t9
        *[op(sd, t8, a0 + i, 8 * i) for i in range(8)],
        op(sd, t8, at_ra, 0x40),
        op(addiu, 0, t9, 168),
        # Copy the format: a level's text is gone when the next one is loaded.
        op(lbu, a0, v1, 0),
        op(sb, t8, v1, 0x50),
        op(addiu, a0, a0, 1),
        op(addiu, t9, t9, -1),
        op(beq, v1, 0, 3),
        op(addiu, t8, t8, 1),
        op(bne, t9, 0, -7),
        0,
        at_ra << 21 | 8,  # jr ra
        0,
    ]


class DebugLog:
    """The disc build calls an empty function where the authors printed. This puts a jump to a logger in it."""

    def __init__(self, pine, version):
        self.pine = pine
        self.version = version
        self.seen = 0
        pine.put(LOG_COUNT, 0)
        pine.write(LOG_CODE, struct.pack(f"<{len(logger_code())}I", *logger_code()))

    def patch(self, level):
        """Loading a level brings the empty function back, so call this again and again."""
        stubs = self.version.print_stubs
        if 0 <= level <= 18:
            stubs += (self.version.level_print_stubs[level],)
        for stub in stubs:
            if self.pine.get(stub, "u32", 2) == (0x27BDFF80, 0xFFA50048):  # the start of the empty function
                self.pine.put(stub + 4, 0)
                self.pine.put(stub, 0x08000000 | LOG_CODE >> 2, "u32")  # j LOG_CODE

    def _string(self, address):
        address &= 0xFFFFFFFF
        if not 0x100000 <= address < 0x2000000:
            return f"<{address:#x}>"
        return self.pine.read(address, 160).split(b"\0")[0].decode("latin1")

    def _text(self, record):
        arguments = list(struct.unpack("<7Q", record[8:64]))

        def fill(match):
            spec = match[0].replace("l", "").replace("h", "")
            if spec == "%%":
                return "%"
            value = arguments.pop(0) if arguments else 0
            if spec[-1] in "feg":
                return spec % struct.unpack("<d", struct.pack("<Q", value))[0]
            if spec[-1] == "s":
                return self._string(value)
            value &= 0xFFFFFFFF
            return spec % (value - (1 << 32) if spec[-1] in "di" and value >> 31 else value)

        text = record[0x50:].split(b"\0")[0].decode("latin1")
        return re.sub(r"%[-+# 0-9.lh]*[a-zA-Z%]", fill, text)

    def poll(self):
        count = self.pine.get(LOG_COUNT)[0]
        for number in range(max(self.seen, count - LOG_RECORDS), count):
            record = self.pine.read(LOG_BUFFER + number % LOG_RECORDS * 0x100, 0x100)
            caller, = struct.unpack("<I", record[0x40:0x44])
            yield caller, self._text(record)
        self.seen = count


def open_debug_menu(pine, version):
    level = pine.get(version.level)[0]
    pine.put(version.game_mode, -1)
    if version.name != "PAL v2.00":
        return
    call = PAL_MENU_UPDATES[level] + 0x2C  # its first call, of sound_update
    instruction = pine.get(call, "u32")[0]
    if instruction >> 26 != 3:
        raise RuntimeError("update_debug_menu is not where it should be")
    font_loader = version.level_print_stubs[level] + FONT_LOADER_FROM_STUB
    pine.write(FONT_CODE, struct.pack(
        "<11I",
        0x27BDFFF0,  # addiu sp, sp, -16
        0xFFBF0000,  # sd ra, 0(sp)
        0x3C080000 | FONT_WANTED >> 16,  # lui t0
        0x8D090000 | FONT_WANTED & 0xFFFF,  # lw t1
        0x11200003,  # beqz t1, over the call
        0,
        0x0C000000 | font_loader >> 2,  # jal
        0xAD000000 | FONT_WANTED & 0xFFFF,  # sw zero: once is enough
        0xDFBF0000,  # ld ra, 0(sp)
        0x08000000 | (instruction & 0x3FFFFFF),  # j sound_update
        0x27BD0010))  # addiu sp, sp, 16
    pine.put(FONT_WANTED, 1)
    pine.put(call, 0x0C000000 | FONT_CODE >> 2, "u32")
    end = time.time() + 5
    while pine.get(FONT_WANTED)[0] and time.time() < end:
        time.sleep(0.05)
    pine.put(call, instruction, "u32")


def go_to_level(pine, version, level):
    pine.put(version.next_level, level)
    pine.put(version.skip_frame, 1)
    pine.put(version.exit_requested, 1)


def number(text):
    return float(text) if "." in text else int(text, 0)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("status")
    for name in ("read", "write", "watch"):
        command = commands.add_parser(name)
        command.add_argument("address", type=lambda text: int(text, 0))
        command.add_argument("value", nargs="+" if name == "write" else "?", type=number, default=1)
        command.add_argument("--type", choices=FORMATS, default="s32")
    commands.add_parser("mobys").add_argument("moby_class", type=int)
    place = commands.add_parser("place")
    place.add_argument("position", nargs=3, type=float)
    place.add_argument("--seconds", type=float, default=2)
    commands.add_parser("level").add_argument("level", type=int, choices=range(19))
    commands.add_parser("menu")
    commands.add_parser("log").add_argument("--level", type=int, choices=range(19), help="go to this level first")
    args = parser.parse_args()
    pine = Pine()
    version = VERSIONS.get(pine.crc())
    if version is None:
        sys.exit(f"The addresses of this disc (CRC {pine.crc()}) are not known.")

    if args.command == "status":
        print(version.name, " level", pine.get(version.level)[0], " game mode", pine.get(version.game_mode)[0])
        print("hero at", *(f"{value:.2f}" for value in pine.get(version.hero + HERO_POS, "f32", 3)),
              " state", hex(pine.get(version.hero + HERO_STATE)[0]), " mode", hex(pine.get(version.hero + HERO_MODE)[0]))
    elif args.command == "read":
        print(*pine.get(args.address, args.type, int(args.value)))
    elif args.command == "write":
        size = struct.calcsize(FORMATS[args.type])
        for index, value in enumerate(args.value):
            pine.put(args.address + size * index, value if args.type == "f32" else int(value), args.type)
    elif args.command == "watch":
        last = None
        while True:
            values = pine.get(args.address, args.type, int(args.value))
            if values != last:
                print(f"{time.strftime('%H:%M:%S')}  ", *values, flush=True)
                last = values
            time.sleep(0.01)
    elif args.command == "mobys":
        start = pine.get(version.mobys_elsewhere.get(pine.get(version.level)[0], version.mobys), "u32")[0]
        for index in range(2048):
            moby = pine.read(start + index * MOBY_SIZE, MOBY_SIZE)
            if struct.unpack_from("<i", moby, 0xAC)[0] != index:  # past the last one
                break
            if struct.unpack_from("<h", moby, 0xA6)[0] == args.moby_class:
                x, y, z = struct.unpack_from("<3f", moby, 0x10)
                print(f"{index:5} at {start + index * MOBY_SIZE:#x}  state {moby[0x20]:3}  ({x:.1f}, {y:.1f}, {z:.1f})")
    elif args.command == "place":
        # The game moves him back, so write the place many times.
        end = time.time() + args.seconds
        while time.time() < end:
            pine.write(version.hero + HERO_POS, struct.pack("<3f", *args.position))
            time.sleep(0.004)
    elif args.command == "level":
        go_to_level(pine, version, args.level)
        print("Press Start to skip the flight.")
    elif args.command == "menu":
        open_debug_menu(pine, version)
        print("Select closes the menu.")
    elif args.command == "log":
        log = DebugLog(pine, version)
        if args.level is not None:
            go_to_level(pine, version, args.level)
        while True:
            log.patch(args.level if args.level is not None else pine.get(version.level)[0])
            for caller, text in log.poll():
                print(f"{caller:#08x}  {text.strip()}", flush=True)
            time.sleep(0.03)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)
