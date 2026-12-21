"""Stops direct UnrealBuildTool calls, which put every session in one machine-wide line."""
import json, re, sys

DIRECT = re.compile(r'\bWin64["\']?\s+["\']?(Development|DebugGame|Debug|Test|Shipping)\b', re.I)
TOOL = re.compile(r'Build\.bat|UnrealBuildTool|\$\w*(build|ubt)\w*', re.I)
READ = re.compile(r'^\s*(grep|rg|git|cat|sed -n|head|tail|Select-String|Get-Content)\b', re.I)

sys.stdin.reconfigure(encoding='utf-8')
data = json.load(sys.stdin)
call = data.get('tool_input', {})
if data.get('tool_name') == 'Write':
    script = call.get('file_path', '').lower().endswith(('.sh', '.bat', '.cmd', '.ps1', '.py'))
    text = call.get('content', '') if script else ''
else:
    text = '\n'.join(l for l in call.get('command', '').splitlines() if not READ.match(l))
if DIRECT.search(text) and TOOL.search(text):
    sys.stderr.reconfigure(encoding='utf-8')
    print('Do not call Build.bat or UnrealBuildTool directly: they block the other sessions. Use '
          'Tools/Build.ps1 (with -Project <copy>/Shadyport.uproject on a copy). See Docs/Rules/Development.md, '
          '«Parallel builds».', file=sys.stderr)
    sys.exit(2)
