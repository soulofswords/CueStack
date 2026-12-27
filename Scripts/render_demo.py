"""Capture Unreal frames, then create a portable review copy."""
from pathlib import Path
import base64, json, hashlib, subprocess, sys
from show import CUE_STACK

root = Path(__file__).resolve().parents[1]
folder = root/'Saved/Review'
folder.mkdir(parents=True, exist_ok=True)
if '--assemble' not in sys.argv:
    exe = root.parent/'UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    import time
    start = time.time()
    subprocess.run([exe,root/'CueStack.uproject','-game','-CueCapture','-RenderOffscreen',
                    '-unattended','-nosound','-ResX=1600','-ResY=900','-ForceRes',
                    '-NoSplash','-ModelContextProtocolPort=18193'],check=True,timeout=1800)
    if any((folder/f'Q{i}.png').stat().st_mtime < start for i in range(1,7)):
        raise RuntimeError('Incomplete capture')
shots = []
for number,name,wait,fade,_ in CUE_STACK:
    data = (folder/f'Q{number}.png').read_bytes()
    shots.append(dict(name=name,fade=fade,image='data:image/png;base64,'+base64.b64encode(data).decode()))
payload = json.dumps(shots)
version = hashlib.sha256(payload.encode()).hexdigest()[:10]
template = Path(__file__).with_name('review.html').read_text('utf8')
(root/'Review.html').write_text(template.replace('__VERSION__',version).replace('__SHOTS__',payload),'utf8')
print('Review',version)
