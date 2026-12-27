"""Generates level, playtest and persona content. Each step is idempotent and run from the command line:

    UnrealEditor-Cmd.exe CueStack.uproject -run=pythonscript -script=build_demo.py -stdout

The commandlet exits when the script returns, so nothing here should start a level or game session.
"""

import unreal

# ---------------------------------------------------------------- Cue stack demo


def material(name, folder, color, emissive):
    asset_path = f"{folder}/M_{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return unreal.EditorAssetLibrary.load_asset(asset_path)

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(f"M_{name}", folder, unreal.Material, unreal.MaterialFactoryNew())
    base = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    base.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    if emissive > 0.0:
        glow = unreal.MaterialEditingLibrary.create_material_expression(
            mat, unreal.MaterialExpressionConstant3Vector, -400, 200)
        glow.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1.0))
        unreal.MaterialEditingLibrary.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    unreal.EditorAssetLibrary.save_asset(asset_path)
    return mat


# Cue channels per fixture: dimmer, shutter, R, G, B, W, pan, pan fine, tilt, tilt fine, zoom.
RIG = [
    ("FOH_1", -700.0, -900.0, 450.0, 64, 96, 60),
    ("FOH_2", 0.0, -1000.0, 450.0, 128, 96, 60),
    ("FOH_3", 700.0, -900.0, 450.0, 192, 96, 60),
    ("Side_L", -1100.0, 0.0, 350.0, 160, 110, 90),
    ("Side_R", 1100.0, 0.0, 350.0, 96, 110, 90),
]

CUE_STACK = [
    (1.0, "Preset - warm wash", 0.0, 2.0, [(140, 255, 150, 60)], [(90, 255, 120, 40)]),
    (1.5, "Top of scene - gobos in", 0.5, 3.0, [(200, 60, 90, 255)], [(0, 0, 0, 0)]),
    (2.0, "Duet - sides in, FOH out", 1.0, 4.0, [(0, 0, 0, 0)], [(180, 255, 200, 120)]),
    (2.5, "Sweep - sides across the deck", 0.0, 6.0, [(60, 40, 60, 255)], [(120, 40, 60, 255)]),
    (3.0, "Blackout", 0.0, 1.5, [(0, 0, 0, 0)], [(0, 0, 0, 0)]),
]


def cue_universe(foh_values, side_values):
    channels = []
    for entry, (pan, tilt, zoom) in zip(foh_values + side_values, [(f[4], f[5], f[6]) for f in RIG]):
        intensity, red, green, blue = entry
        channels.extend([intensity, 255, red, green, blue, 0, pan, 0, tilt, 0, zoom])
    return channels + [0] * (512 - len(channels))


def build_cue_list():
    path = "/Game/Shows/LS_Demo"
    show = (unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path)
            else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                "LS_Demo", "/Game/Shows", unreal.load_class(None, "/Script/CueStack.CueList"), unreal.DataAssetFactory()))

    cues = []
    for number, label, wait, fade, foh, sides in CUE_STACK:
        universe = unreal.CueUniverse()
        universe.set_editor_property("universe", 1)
        universe.set_editor_property("channels", bytearray(cue_universe(foh, sides)))

        cue = unreal.Cue()
        cue.set_editor_property("number", number)
        cue.set_editor_property("label", label)
        cue.set_editor_property("wait_time", wait)
        cue.set_editor_property("fade_time", fade)
        cue.set_editor_property("look", [universe])
        cues.append(cue)

    show.set_editor_property("show_name", "Demo - Act 1 opening")
    show.set_editor_property("cues", cues)
    unreal.EditorAssetLibrary.save_asset(path)


# ---------------------------------------------------------------- Playtest level

PLAYTEST_PACKAGE = "/Game/Playtest/PlaytestLevel"
PLAYTEST_SPEC = "/Game/Playtest/LevelSpec_Playtest"

BLOCKS = [
    # kind: 0 solid, 1 hazard (touch is a death), 2 the exit goal
    ((0.0, -900.0, -100.0), (600.0, 900.0, 0.0), 0),     # spawn floor
    ((620.0, -300.0, -100.0), (900.0, 300.0, 0.0), 0),   # narrow landing across the first gap
    ((920.0, -500.0, -100.0), (2600.0, 500.0, 0.0), 0),  # run-out to the exit
    ((1500.0, -500.0, 0.0), (1580.0, 500.0, 60.0), 1),   # trap in the run-out
    ((1700.0, -500.0, 0.0), (2300.0, 500.0, 600.0), 2),  # the exit
]


def level_block(minimum, maximum, kind=0):
    result = unreal.LevelBlock()
    result.set_editor_property("min", unreal.Vector(*minimum))
    result.set_editor_property("max", unreal.Vector(*maximum))
    result.set_editor_property("hazard", kind == 1)
    return result


def spec_block(block_type, minimum, maximum, kind=0):
    result = block_type()
    result.set_editor_property("min", unreal.Vector(*minimum))
    result.set_editor_property("max", unreal.Vector(*maximum))
    result.set_editor_property("hazard", kind == 1)
    return result


def build_playtest_spec():
    spec = (unreal.EditorAssetLibrary.load_asset(PLAYTEST_SPEC)
            if unreal.EditorAssetLibrary.does_asset_exist(PLAYTEST_SPEC)
            else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                "LevelSpec_Playtest", "/Game/Playtest", unreal.LevelSpec, unreal.DataAssetFactory()))
    block_type = type(spec.get_editor_property("blocks")[0])

    spec.set_editor_property("level_name", "Two Gaps")
    spec.set_editor_property("blocks", [spec_block(block_type, lo, hi, kind) for lo, hi, kind in BLOCKS])
    spec.set_editor_property("spawn_location", unreal.Vector(100.0, 0.0, 100.0))
    spec.set_editor_property("exit_box", spec_block(block_type, (1700.0, -500.0, 0.0), (2300.0, 500.0, 600.0), 2))
    spec.set_editor_property("kill_z", -1000.0)
    unreal.EditorAssetLibrary.save_asset(PLAYTEST_SPEC)


def build_playtest_level():
    subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(PLAYTEST_PACKAGE):
        subsystem.load_level(PLAYTEST_PACKAGE)
        for actor in unreal.EditorLevelLibrary.get_all_level_actors():
            actor.destroy_actor()
    else:
        subsystem.new_level(PLAYTEST_PACKAGE, False)

    unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(0, 0, 2000), unreal.Rotator(-50, -30, 0)).set_actor_label("Sun")
    unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1000))

    builder = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.LevelBuilder, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    builder.set_actor_label("PlaytestLevel")
    builder.set_editor_property("spec", unreal.EditorAssetLibrary.load_asset(PLAYTEST_SPEC))
    builder.set_editor_property("floor_material", material("Floor", "/Game/Playtest", (0.05, 0.06, 0.08), 0.0))
    builder.set_editor_property("hazard_material", material("Hazard", "/Game/Playtest", (0.9, 0.05, 0.05), 1.5))
    builder.set_editor_property("exit_material", material("Exit", "/Game/Playtest", (0.0, 1.0, 0.5), 2.0))

    subsystem.save_current_level()


def main():
    build_cue_list()
    build_playtest_spec()
    build_playtest_level()
    unreal.log("CONTENT_DONE")


main()
