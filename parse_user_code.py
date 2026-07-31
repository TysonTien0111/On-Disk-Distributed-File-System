import re

with open('all_user_code.txt', 'r') as f:
    text = f.read()

functions = {}
current_func = None
current_body = []

for line in text.split('\n'):
    m = re.match(r'^(?:[a-zA-Z_]\w*\s+)*([a-zA-Z_]\w*)\s+LocalFileSystem::([a-zA-Z_]\w*)\s*\(', line)
    if m:
        if current_func and current_body:
            functions[current_func] = '\n'.join(current_body)
        current_func = m.group(2)
        current_body = [line]
    elif current_func:
        current_body.append(line)
        if line.startswith('}') or line.startswith('}"'):
            functions[current_func] = '\n'.join(current_body)
            current_func = None
            current_body = []

for name, body in functions.items():
    print(f"--- {name} ---")
    print(body)
