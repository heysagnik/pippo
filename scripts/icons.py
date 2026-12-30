# Renders assets/pippo.svg in the browser, cropped to its tile, into the program and web icons.
import io, struct
from PIL import Image
from playwright.sync_api import sync_playwright

svg = open('assets/pippo.svg', encoding='utf-8').read()
APP = [16, 20, 24, 30, 32, 36, 40, 48, 56, 60, 64, 70, 72, 80, 84, 96, 98, 108, 112, 120, 126, 128, 140, 256]

with sync_playwright() as p:
    browser = p.chromium.launch(channel='msedge', args=['--force-color-profile=srgb'])
    page = browser.new_page(viewport={'width': 300, 'height': 300})

    def png(s, back=None):
        one = svg.replace('width="1024" height="1024" viewBox="0 0 1024 1024"', f'width="{s}" height="{s}" viewBox="100 100 824 824"')
        page.set_content(f'<body style="margin:0;background:{back or "transparent"}">{one}</body>')
        return page.screenshot(clip={'x': 0, 'y': 0, 'width': s, 'height': s}, omit_background=back is None)

    frames = {s: png(s) for s in APP}

    def ico(path, sizes):
        offset = 6 + 16 * len(sizes)
        head = struct.pack('<HHH', 0, 1, len(sizes))
        body = b''
        for s in sizes:
            head += struct.pack('<BBBBHHII', s % 256, s % 256, 0, 0, 1, 32, len(frames[s]), offset + len(body))
            body += frames[s]
        open(path, 'wb').write(head + body)

    # Windows' own sizes, and the three the app draws (32, 48, 56 pt) at 100% to 250%.
    ico('assets/pippo.ico', APP)
    ico('web/app/favicon.ico', [16, 32, 48, 256])
    open('web/app/apple-icon.png', 'wb').write(png(180, '#08071a'))
    browser.close()
