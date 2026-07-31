import json
import re

with open('/home/hades/.gemini/antigravity-cli/brain/8e2b44a0-0a11-4d96-aed3-ede15c783a89/.system_generated/logs/transcript_full.jsonl', 'r') as f:
    for line in f:
        data = json.loads(line)
        if data.get('type') == 'VIEW_FILE' and 'LocalFileSystem.cpp' in data.get('content', '') and 'Total Lines: 554' in data.get('content', ''):
            print("FOUND")
            content = data['content']
            # extract lines starting with number: 
            lines = content.split('\n')
            extracted = []
            for l in lines:
                m = re.match(r'^\d+:\s(.*)$', l)
                if m:
                    extracted.append(m.group(1))
            with open('recovered_lfs.cpp', 'w') as out:
                out.write('\n'.join(extracted))
