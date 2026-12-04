#!/usr/bin/env python3
"""把 zh-CN/dashboard_source_zh-CN.html 压成 index_html.h。

改完页面必须跑一次，否则烧进去的还是旧界面。
"""
import gzip
import io
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'zh-CN', 'dashboard_source_zh-CN.html')
DST = os.path.join(ROOT, 'index_html.h')

raw = open(SRC, 'rb').read()
buf = io.BytesIO()
with gzip.GzipFile(fileobj=buf, mode='wb', compresslevel=9, mtime=0) as gz:
    gz.write(raw)
data = buf.getvalue()

lines = []
for i in range(0, len(data), 16):
    chunk = data[i:i + 16]
    lines.append('  ' + ', '.join('0x%02x' % b for b in chunk) + ',')

header = f'''#pragma once
#include <Arduino.h>

// Generated from zh-CN/dashboard_source_zh-CN.html (中文界面)
// Raw HTML: {len(raw)} bytes | gzip: {len(data)} bytes
static const uint8_t INDEX_HTML_GZ[] PROGMEM = {{
'''
footer = f'''}};
static const size_t INDEX_HTML_GZ_LEN = {len(data)};
'''

with open(DST, 'w', encoding='utf8', newline='\n') as f:
    f.write(header + '\n'.join(lines) + '\n' + footer)

print('raw=%d gz=%d -> %s' % (len(raw), len(data), DST))
