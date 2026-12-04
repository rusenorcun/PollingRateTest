"""
Generates src/padlist.h (known game controller VID/PID table) from SDL's
controller list.

Source: https://github.com/libsdl-org/SDL/blob/main/src/joystick/controller_list.h
        Copyright (C) Valve Corporation, zlib license (see the header of the
        generated file). Only the VID/PID, controller family and the device
        name (third field, otherwise the trailing comment) are taken.

Usage:  python tools/gen-padlist.py path/to/controller_list.h > src/padlist.h
"""
import re
import sys

FAMILY = {
    'XBox360Controller': 'PADT_XBOX360',
    'XBoxOneController': 'PADT_XBOXONE',
    'XBoxEliteController': 'PADT_XBOXONE',
    'PS3Controller': 'PADT_PS3',
    'PS4Controller': 'PADT_PS4',
    'XInputPS4Controller': 'PADT_PS4',
    'PS5Controller': 'PADT_PS5',
    'PS5EdgeController': 'PADT_PS5',
    'SwitchProController': 'PADT_SWITCH',
    'SwitchJoyConLeft': 'PADT_SWITCH',
    'SwitchJoyConRight': 'PADT_SWITCH',
    'SwitchJoyConPair': 'PADT_SWITCH',
    'SwitchInputOnlyController': 'PADT_SWITCH',
    'XInputSwitchController': 'PADT_SWITCH',
    'Switch2ProController': 'PADT_SWITCH',
    'Switch2InputOnlyController': 'PADT_SWITCH',
    'SteamController': 'PADT_STEAM',
    'SteamControllerV2': 'PADT_STEAM',
    'SteamControllerNeptune': 'PADT_STEAM',
    'SteamControllerTriton': 'PADT_STEAM',
    'HoriSteamController': 'PADT_STEAM',
    '8BitDoController': 'PADT_OTHER',
    'MobileTouch': None,                 # not a physical controller
    'UnknownNonSteamController': 'PADT_OTHER',
}

# comments that are notes, not device names
JUNK = re.compile(r'^(unknown( controller)?|from sdl|actually .*|.*maybe break out.*|logitech xinput)$', re.I)

# developer notes inside otherwise good names
NOTES = [
    (re.compile(r'\s*\((?:no |with |uses )[^)]*\)', re.I), ''),
    (re.compile(r'\s+-\s+might .*$', re.I), ''),
    (re.compile(r'\s*added from user log', re.I), ''),
    (re.compile(r'"'), ''),
]

ENTRY = re.compile(
    r'^\s*\{\s*MAKE_CONTROLLER_ID\(\s*0x([0-9a-fA-F]{4})\s*,\s*0x([0-9a-fA-F]{4})\s*\)\s*,\s*'
    r'k_eControllerType_(\w+)\s*,\s*(NULL|"((?:[^"\\]|\\.)*)")\s*\}\s*,?\s*(?://\s*(.*))?$')


def c_str(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def main(path):
    seen = set()
    rows = []
    for line in open(path, encoding='utf-8'):
        if line.lstrip().startswith('//'):
            continue  # commented-out entry
        m = ENTRY.match(line.rstrip('\n'))
        if not m:
            continue
        vid, pid = int(m.group(1), 16), int(m.group(2), 16)
        fam = FAMILY.get(m.group(3), 'PADT_OTHER')
        if fam is None or (vid, pid) in seen:
            continue
        seen.add((vid, pid))
        name = m.group(5) or (m.group(6) or '').strip()
        for rx, rep in NOTES:
            name = rx.sub(rep, name)
        name = re.sub(r'\s+', ' ', name).strip(' .')
        if not name or JUNK.match(name):
            name = None
        rows.append((vid, pid, fam, name))
    rows.sort()

    out = sys.stdout
    out.reconfigure(encoding='utf-8', newline='\n')
    out.write('''/*
 * Polling Rate Test - bilinen oyun kumandalari / known game controllers
 *
 * BU DOSYA OTOMATIK URETILIR / GENERATED FILE - do not edit by hand.
 *   python tools/gen-padlist.py controller_list.h > src/padlist.h
 *
 * Kaynak / Source: SDL, src/joystick/controller_list.h
 *   https://github.com/libsdl-org/SDL/blob/main/src/joystick/controller_list.h
 * Altered from the original: only VID, PID, controller family and device
 * name are kept, reformatted into a C table.
 *
 * Original notice:
 *   Copyright (C) Valve Corporation
 *
 *   This software is provided 'as-is', without any express or implied
 *   warranty.  In no event will the authors be held liable for any damages
 *   arising from the use of this software.
 *
 *   Permission is granted to anyone to use this software for any purpose,
 *   including commercial applications, and to alter it and redistribute it
 *   freely, subject to the following restrictions:
 *
 *   1. The origin of this software must not be misrepresented; you must not
 *      claim that you wrote the original software. If you use this software
 *      in a product, an acknowledgment in the product documentation would be
 *      appreciated but is not required.
 *   2. Altered source versions must be plainly marked as such, and must not be
 *      misrepresented as being the original software.
 *   3. This notice may not be removed or altered from any source distribution.
 */
#ifndef POLLRATE_PADLIST_H
#define POLLRATE_PADLIST_H

/* VID, PID sirali; ad NULL ise aile adindan "PS4 uyumlu kontrolcu" gibi bir ad uretilir.
 * Adlar UTF-8 (derleme /utf-8 ile). */
typedef struct { unsigned short vid, pid; unsigned char family; const char *name; } PadListEntry;

static const PadListEntry kPadList[] = {
''')
    for vid, pid, fam, name in rows:
        out.write('    {0x%04X, 0x%04X, %s, %s},\n' % (vid, pid, fam, c_str(name) if name else 'NULL'))
    out.write('''};

#endif
''')
    print('%d entries' % len(rows), file=sys.stderr)


if __name__ == '__main__':
    main(sys.argv[1])
