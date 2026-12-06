#!/usr/bin/env python3
"""Edit a web page stored as a gzip byte array in src/wdoc/*_htm.h.

Print a page:
    tools/patch_page.py --dump src/wdoc/english_config_htm.h

Replace text in a page, in order. Each OLD text must occur exactly once
in the page as it stands when that replacement runs, or nothing is written:
    tools/patch_page.py src/wdoc/english_config_htm.h OLD NEW [OLD NEW ...]

The header keeps its array and length variable names.
"""

import gzip
import re
import sys

ARRAY_RE = re.compile(r'const\s+unsigned\s+char\s+(\w+)\[\]\s*PROGMEM')
LENGTH_RE = re.compile(r'unsigned\s+int\s+(\w+)\s*=')


def read_page(path):
    with open(path) as f:
        text = f.read()
    array = ARRAY_RE.search(text)
    length = LENGTH_RE.search(text)
    if not array:
        sys.exit(f'{path}: no byte array found')
    body = text[array.end():]
    raw = bytes(int(h, 16) for h in re.findall(r'0x([0-9a-fA-F]{2})', body))
    names = (array.group(1), length.group(1) if length else None)
    return gzip.decompress(raw).decode('utf-8'), names


def write_page(path, html, names):
    array_name, length_name = names
    packed = gzip.compress(html.encode('utf-8'), compresslevel=9, mtime=0)
    lines = [f'const unsigned char {array_name}[] PROGMEM = {{']
    for i in range(0, len(packed), 12):
        chunk = ', '.join(f'0x{b:02x}' for b in packed[i:i + 12])
        lines.append(f'  {chunk}' + (',' if i + 12 < len(packed) else ''))
    lines.append('};')
    if length_name:
        lines.append(f'unsigned int {length_name} = {len(packed)};')
    lines.append('')
    with open(path, 'w') as f:
        f.write('\n'.join(lines))


def main(argv):
    if len(argv) == 3 and argv[1] == '--dump':
        print(read_page(argv[2])[0])
        return
    if len(argv) < 4 or len(argv) % 2 != 0:
        sys.exit(__doc__)

    path, pairs = argv[1], argv[2:]
    html, names = read_page(path)
    for old, new in zip(pairs[0::2], pairs[1::2]):
        count = html.count(old)
        if count != 1:
            sys.exit(f'{path}: expected one match, found {count}: {old[:60]!r}')
        html = html.replace(old, new)
    write_page(path, html, names)
    print(f'{path}: {len(pairs) // 2} replacement(s) written')


if __name__ == '__main__':
    main(sys.argv)
