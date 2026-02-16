#!/usr/bin/env python3
"""Decompress english_control_htm.h, inject quiet hours card, recompress."""

import gzip
import re
import sys
import os

HEADER_PATH = os.path.join(os.path.dirname(__file__), '..', 'src', 'wdoc', 'english_control_htm.h')


def read_c_header(path):
    """Extract byte array from C header and decompress."""
    with open(path, 'r') as f:
        content = f.read()
    hex_bytes = re.findall(r'0x([0-9a-fA-F]{2})', content)
    raw = bytes(int(h, 16) for h in hex_bytes)
    return gzip.decompress(raw)


def write_c_header(path, html_bytes):
    """Gzip HTML and write as C header byte array."""
    compressed = gzip.compress(html_bytes, compresslevel=9)
    lines = ['const unsigned char control_htm_gz[] PROGMEM = {']
    for i in range(0, len(compressed), 12):
        chunk = compressed[i:i+12]
        hex_str = ', '.join(f'0x{b:02x}' for b in chunk)
        if i + 12 < len(compressed):
            hex_str += ','
        lines.append(f'  {hex_str}')
    lines.append('};')
    lines.append(f'unsigned int control_htm_gz_len = {len(compressed)};')
    lines.append('')
    with open(path, 'w') as f:
        f.write('\n'.join(lines))


# Quiet hours HTML card — matches existing card pattern (ptc-control, humidity-control)
# NB: class=card unquoted + horizontal/layout/etc as HTML attributes, not CSS classes
QH_HTML = ('<div id=quiet-hours class=card horizontal layout main-justified cross-center>'
           '<h6>Quiet Hours</h6>'
           '<div layout horizontal cross-center>'
           '<label><input type=checkbox id=qh_en> Enabled</label>'
           '</div>'
           '<div layout horizontal cross-center>'
           '<h6 class=inline-header>Start</h6>'
           '<input type=time id=qh_start value="22:00">'
           '</div>'
           '<div layout horizontal cross-center>'
           '<h6 class=inline-header>End</h6>'
           '<input type=time id=qh_end value="07:00">'
           '</div>'
           '<div layout horizontal cross-center>'
           '<span id=qh_st></span>'
           '</div>'
           '<div class=card-footer>'
           '<button class="btn btn--raised" style=max-width:200px onclick=QH.apply()>Apply</button>'
           '</div>'
           '</div>')

# Quiet hours JS — follows PTC/HC pattern, uses s_ajax
QH_JS = ('var QH={'
         'init:function(){QH.load()},'
         'load:function(){'
         's_ajax({url:"/quiethours",m:"GET",success:function(d){'
         'var j=JSON.parse(d);'
         'Q("#qh_en").checked=!!j.en;'
         'if(j.start)Q("#qh_start").value=j.start;'
         'if(j.end)Q("#qh_end").value=j.end;'
         'Q("#qh_st").textContent=j.active?"Active (quiet)":"Inactive";'
         'Q("#qh_st").style.color=j.active?"#e91":"#4a4";'
         '},fail:function(){}});'
         '},'
         'apply:function(){'
         'var d=JSON.stringify({en:Q("#qh_en").checked?1:0,start:Q("#qh_start").value,end:Q("#qh_end").value});'
         's_ajax({url:"/quiethours",m:"POST",data:"data="+encodeURIComponent(d),success:function(){'
         'Q("#qh_st").textContent="Saved";Q("#qh_st").style.color="#4a4";'
         'setTimeout(function(){QH.load()},500);'
         '},fail:function(){Q("#qh_st").textContent="Error";Q("#qh_st").style.color="red";}});'
         '}'
         '};')


def inject(html):
    """Inject quiet hours into control page HTML."""
    if 'quiet-hours' in html:
        print("Quiet hours already injected, skipping")
        return html

    # 1. Insert HTML card inside <div viewport> container.
    #    Original: ...HC_apply()>Apply</button></div></div></div><footer
    #    3 closing divs: card-footer, humidity-control, viewport.
    #    Replace to splice QH card between humidity-control close and viewport close.
    marker = '</div></div></div><footer'
    idx = html.find(marker)
    if idx == -1:
        print("ERROR: could not find </div></div></div><footer marker", file=sys.stderr)
        sys.exit(1)
    replacement = '</div></div>' + QH_HTML + '</div><footer'
    html = html[:idx] + replacement + html[idx + len(marker):]
    print(f"  Inserted HTML card inside viewport at position {idx}")

    # 2. Insert QH JS object before the last </script>
    last_script = html.rfind('</script>')
    if last_script == -1:
        print("ERROR: could not find </script>", file=sys.stderr)
        sys.exit(1)
    html = html[:last_script] + QH_JS + html[last_script:]
    print(f"  Inserted JS before </script> at position {last_script}")

    # 3. Add QH.init() call in initctrl after PTC.init(...)
    #    Pattern: PTC.init(Q("#ptc-control")),
    ptc_init = 'PTC.init(Q("#ptc-control"))'
    idx = html.find(ptc_init)
    if idx == -1:
        print("ERROR: could not find PTC.init() call", file=sys.stderr)
        sys.exit(1)
    # Insert after the comma following PTC.init(...)
    insert_after = idx + len(ptc_init) + 1  # skip the comma
    html = html[:insert_after] + 'QH.init(),' + html[insert_after:]
    print(f"  Inserted QH.init() after PTC.init()")

    return html


def main():
    if len(sys.argv) > 1 and sys.argv[1] == '--dump':
        html = read_c_header(HEADER_PATH).decode('utf-8')
        print(html)
        return

    if len(sys.argv) > 1 and sys.argv[1] == '--dump-to-file':
        html = read_c_header(HEADER_PATH).decode('utf-8')
        out = os.path.join(os.path.dirname(__file__), 'control_htm_dump.html')
        with open(out, 'w') as f:
            f.write(html)
        print(f"Dumped to {out} ({len(html)} bytes)")
        return

    print("Reading and decompressing control page...")
    html = read_c_header(HEADER_PATH).decode('utf-8')
    print(f"Decompressed: {len(html)} bytes")

    print("Injecting quiet hours...")
    html = inject(html)
    print(f"After injection: {len(html)} bytes")

    print("Compressing and writing header...")
    write_c_header(HEADER_PATH, html.encode('utf-8'))
    print("Done!")


if __name__ == '__main__':
    main()
