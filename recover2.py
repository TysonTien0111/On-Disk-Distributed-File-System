import json
import re

file_lines = {}
max_step = -1

with open('/home/hades/.gemini/antigravity-cli/brain/8e2b44a0-0a11-4d96-aed3-ede15c783a89/.system_generated/logs/transcript_full.jsonl', 'r') as f:
    for line in f:
        data = json.loads(line)
        if data.get('type') == 'VIEW_FILE' and 'LocalFileSystem.cpp' in data.get('content', '') and 'Showing lines 1 to 55' in data.get('content', ''):
            # This is a full view_file
            content = data['content']
            lines = content.split('\n')
            for l in lines:
                m = re.match(r'^(\d+):\s(.*)$', l)
                if m:
                    file_lines[int(m.group(1))] = m.group(2)

with open('recovered_full.cpp', 'w') as out:
    for i in range(1, max(file_lines.keys()) + 1 if file_lines else 0):
        out.write(file_lines.get(i, '') + '\n')
