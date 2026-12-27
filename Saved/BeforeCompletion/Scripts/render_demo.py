"""Renders the demo stage for review. Run while the editor is closed:

    UnrealEditor-Cmd.exe CueStack.uproject -exec="py Scripts/render_demo.py"

The script queues the screenshots, waits while the engine draws frames and writes them, then exits.
"""

import unreal

LEVEL_PACKAGE = "/Game/Maps/Stage"
OUT_DIR = "/Game/Screenshots"
CAMERA = unreal.Vector(0.0, -2400.0, 420.0)
LOOK_AT = unreal.Vector(0.0, 200.0, 150.0)

# Cue index on the stack, output file name.
SHOTS = [
    (0, "01_preset"),
    (1, "02_top_of_scene"),
    (3, "03_sweep"),
]


def main():
    subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    subsystem.load_level(LEVEL_PACKAGE)

    view_target = unreal.MathLibrary.find_look_at_rotation(CAMERA, LOOK_AT)
    unreal.EditorLevelLibrary.set_level_viewport_camera_info(CAMERA, view_target)

    world = unreal.EditorLevelLibrary.get_editor_world()
    cue_stack = unreal.SubsystemBlueprintLibrary.get_world_subsystem(
        world, unreal.load_class(None, "/Script/CueStack.CueStackSubsystem"))

    for index, name in SHOTS:
        cue_stack.go_to(index)
        # Land the fade by hand; a commandlet does not simulate the seconds a real fade would take.
        cue_stack.tick(20.0)
        unreal.AutomationLibrary.take_high_res_screenshot(1600, 900, f"{OUT_DIR}/{name}.png")
        unreal.log(f"Requested screenshot for cue index {index}")

    # Long enough for composition, shot capture and PNG export at 1600x900.
    unreal.AutomationLibrary.finish_loading_after_delay(15.0)


main()
