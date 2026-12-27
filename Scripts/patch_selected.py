"""In Unreal Python, run py "G:/Unreal engine/CueStack/Scripts/patch_selected.py" "file.gdtf" "mode" 1 1
Select CueFixture actors first. Applies a sequential single-universe patch in label order.
"""
from pathlib import Path
import sys
import unreal
sys.path.insert(0, str(Path(__file__).resolve().parent))
from show import read_mode, PATCH

def apply(path,mode,universe,start):
    patch = read_mode(path,mode)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_selected_level_actors()
    heads = sorted((a for a in actors if isinstance(a,unreal.CueFixture)),key=lambda a:a.get_actor_label())
    if not heads or len(heads)!=len(actors):
        raise ValueError("Select only CueFixture heads")
    stride = max(patch.values())
    if universe<1 or start<1 or start+len(heads)*stride>513:
        raise ValueError("Patch exceeds one universe")
    if not {'red_channel','green_channel','blue_channel','dimmer_channel'} <= patch.keys():
        raise ValueError("This actor needs an RGB profile with dimmer")
    with unreal.ScopedEditorTransaction("Apply CueStack patch"):
        for i,head in enumerate(heads):
            head.modify()
            head.set_editor_property('universe',universe)
            for prop in PATCH:
                head.set_editor_property(prop,start-1+i*stride+patch[prop] if prop in patch else 0)
    unreal.log(f"Patched {len(heads)} fixtures, U{universe}, {start} to {start+len(heads)*stride-1}")

if len(sys.argv)!=5:
    raise ValueError("Expected profile.gdtf, mode name, universe and first channel")
apply(sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]))
