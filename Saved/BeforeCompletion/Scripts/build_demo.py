"""Generates the CueStack demo: a small stage, a rig of patched fixtures and a show of cues.

Run with the editor closed:
    UnrealEditor-Cmd.exe CueStack.uproject -run=pythonscript -script=Scripts/build_demo.py
"""

import unreal

LEVEL_PACKAGE = "/Game/Maps/Stage"
SHOW_PACKAGE = "/Game/Shows/LS_Demo"

# Each fixture: name, x, y, z, pan range, tilt range.
# Channels: 1 dimmer, 2 shutter, 3 R, 4 G, 5 B, 6 W, 7 pan, 8 pan fine, 9 tilt, 10 tilt fine, 11 zoom.
RIG = [
    ("FOH_1", -700.0, -900.0, 450.0, 45.0, 60.0),
    ("FOH_2", 0.0, -1000.0, 450.0, 45.0, 60.0),
    ("FOH_3", 700.0, -900.0, 450.0, 45.0, 60.0),
    ("Side_L", -1100.0, 0.0, 350.0, 30.0, 60.0),
    ("Side_R", 1100.0, 0.0, 350.0, 30.0, 60.0),
]

CUE_STACK = [
    # number, label, wait, fade, [(intensity, r, g, b, w, pan, tilt, zoom)]
    (1.0, "Preset - warm wash", 0.0, 2.0, [
        (140, 255, 150, 60, 0, 64, 96, 60),
        (140, 255, 150, 60, 0, 128, 96, 60),
        (140, 255, 150, 60, 0, 192, 96, 60),
        (90, 255, 120, 40, 0, 160, 110, 90),
        (90, 255, 120, 40, 0, 96, 110, 90),
    ]),
    (1.5, "Top of scene - gobos in", 0.5, 3.0, [
        (200, 60, 90, 255, 0, 64, 70, 30),
        (200, 60, 90, 255, 0, 128, 70, 30),
        (200, 60, 90, 255, 0, 192, 70, 30),
        (0, 0, 0, 0, 0, 160, 110, 90),
        (0, 0, 0, 0, 0, 96, 110, 90),
    ]),
    (2.0, "Duet - sides in, FOH out", 1.0, 4.0, [
        (0, 0, 0, 0, 0, 64, 96, 60),
        (0, 0, 0, 0, 0, 128, 96, 60),
        (0, 0, 0, 0, 0, 192, 96, 60),
        (180, 255, 200, 120, 80, 150, 100, 25),
        (180, 255, 200, 120, 80, 106, 100, 25),
    ]),
    (2.5, "Sweep - sides across the deck", 0.0, 6.0, [
        (60, 40, 60, 255, 0, 64, 96, 60),
        (60, 40, 60, 255, 0, 128, 96, 60),
        (60, 40, 60, 255, 0, 192, 96, 60),
        (120, 40, 60, 255, 0, 60, 120, 45),
        (120, 40, 60, 255, 0, 196, 120, 45),
    ]),
    (3.0, "Blackout", 0.0, 1.5, [
        (0, 0, 0, 0, 0, 64, 96, 60),
        (0, 0, 0, 0, 0, 128, 96, 60),
        (0, 0, 0, 0, 0, 192, 96, 60),
        (0, 0, 0, 0, 0, 160, 110, 90),
        (0, 0, 0, 0, 0, 96, 110, 90),
    ]),
]


def find_or_create(asset_path, asset_class):
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return unreal.EditorAssetLibrary.load_asset(asset_path)
    return None


def material(name, color):
    asset_path = f"/Game/Materials/M_{name}"
    existing = find_or_create(asset_path, unreal.Material)
    if existing:
        return existing

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(f"M_{name}", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    base = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    base.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Commandlets have no renderer, so this only works when run from the editor UI.
    try:
        unreal.MaterialEditingLibrary.recompile_material(mat)
    except RuntimeError as error:
        unreal.log_warning(f"Material compiled on load instead: {error}")
    unreal.EditorAssetLibrary.save_asset(asset_path)
    return mat


def load_engine_mesh(name):
    return unreal.EditorAssetLibrary.load_asset(f"/Engine/BasicShapes/{name}.{name}")


def spawn(actor_class, label, location, rotation=unreal.Rotator(0, 0, 0)):
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = subsystem.spawn_actor_from_class(actor_class, location, rotation)
    actor.set_actor_label(label)
    return actor


def add_rect(actor, material_asset, scale):
    comp = actor.static_mesh_component
    comp.set_static_mesh(load_engine_mesh("Cube"))
    comp.set_material(0, material_asset)
    actor.set_actor_scale3d(scale)


def build_level():
    subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    # The demo is fully generated, so wipe whatever the level already holds instead of recreating the asset
    # (a deleted level asset stays referenced by the editor until it closes, which blocks new_level).
    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PACKAGE):
        subsystem.load_level(LEVEL_PACKAGE)
        for actor in unreal.EditorLevelLibrary.get_all_level_actors():
            actor.destroy_actor()
    else:
        subsystem.new_level(LEVEL_PACKAGE, False)

    stage_mat = material("StageDeck", (0.02, 0.02, 0.025))
    brick_mat = material("BackWall", (0.06, 0.05, 0.045))
    truss_mat = material("Truss", (0.01, 0.01, 0.012))

    deck = spawn(unreal.StaticMeshActor, "StageDeck", unreal.Vector(0, 0, 0))
    add_rect(deck, stage_mat, unreal.Vector(25, 25, 1))

    back = spawn(unreal.StaticMeshActor, "BackWall", unreal.Vector(0, 900, 500))
    add_rect(back, brick_mat, unreal.Vector(26, 0.5, 10))

    truss = spawn(unreal.StaticMeshActor, "FOHTruss", unreal.Vector(0, -900, 520))
    add_rect(truss, truss_mat, unreal.Vector(18, 0.3, 0.3))

    spawn(unreal.DirectionalLight, "BacklightFill", unreal.Vector(0, 0, 1000),
          unreal.Rotator(-60, 40, 0))
    spawn(unreal.SkyLight, "Sky", unreal.Vector(0, 0, 2000))

    for name, x, y, z, pan_range, tilt_range in RIG:
        fixture = spawn(unreal.load_class(None, "/Script/CueStack.CueFixture"), name, unreal.Vector(x, y, z))
        fixture.set_editor_property("universe", 1)
        for prop, channel in [("dimmer_channel", 1), ("shutter_channel", 2), ("red_channel", 3),
                              ("green_channel", 4), ("blue_channel", 5), ("white_channel", 6),
                              ("pan_channel", 7), ("pan_fine_channel", 8), ("tilt_channel", 9),
                              ("tilt_fine_channel", 10), ("zoom_channel", 11)]:
            fixture.set_editor_property(prop, channel)
        fixture.set_editor_property("pan_range_degrees", pan_range)
        fixture.set_editor_property("tilt_range_degrees", tilt_range)
        if y < 0:  # FOH fixtures look at the deck, sides look across it.
            fixture.set_actor_rotation(unreal.Rotator(-90, 0, 0), False)

    subsystem.save_current_level()
    return unreal.EditorAssetLibrary.load_asset(LEVEL_PACKAGE)


def build_show():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    # Deleting a referenced asset leaves it half alive (same trap as the level), so fill it in place instead.
    existing = find_or_create(SHOW_PACKAGE, None)
    if existing:
        existing.set_editor_property("show_name", "Demo — Act 1 opening")
        existing.set_editor_property("cues", build_cues())
        unreal.EditorAssetLibrary.save_asset(SHOW_PACKAGE)
        return existing

    show = tools.create_asset("LS_Demo", "/Game/Shows", unreal.load_class(None, "/Script/CueStack.CueList"),
                              unreal.DataAssetFactory())
    show.set_editor_property("show_name", "Demo — Act 1 opening")
    show.set_editor_property("cues", build_cues())
    unreal.EditorAssetLibrary.save_asset(SHOW_PACKAGE)
    return show


def build_cues():
    cues = []
    for number, label, wait, fade, values in CUE_STACK:
        universe = unreal.CueUniverse()
        universe.set_editor_property("universe", 1)

        channels = []
        for fixture_values in values:
            intensity, r, g, b, w, pan, tilt, zoom = fixture_values
            channels.extend([intensity, 255, r, g, b, w, pan, 0, tilt, 0, zoom])

        while len(channels) < 512:
            channels.append(0)
        universe.set_editor_property("channels", bytearray(channels))

        cue = unreal.Cue()
        cue.set_editor_property("number", number)
        cue.set_editor_property("label", label)
        cue.set_editor_property("wait_time", wait)
        cue.set_editor_property("fade_time", fade)
        cue.set_editor_property("look", [universe])
        cues.append(cue)

    return cues


def main():
    build_level()
    build_show()
    unreal.log("CueStack demo generated.")


main()
