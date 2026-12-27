"""Draws the editor preview of the Cue Stack panel into a viewport screenshot.

This is a layout mock-up for review only: the real panel is Slate code in CueStackEditor and cannot be
screenshotted from a commandlet. Run while the editor is closed:

    UnrealEditor-Cmd.exe CueStack.uproject -run=pythonscript -script=Scripts/composite_mockup.py
"""

import unreal

LEVEL_PACKAGE = "/Game/Maps/Stage"
SHOW_NAME = "Demo — Act 1 opening"
RENDER_OUT = "/Game/Screenshots/01_preset.png"
MOCKUP_OUT = "/Game/Screenshots/01_editor_preview.png"

PANEL_WIDTH = 460
TITLE_BUTTONS = [("GO", True), ("BACK", False), ("REC", False)]
STATUS = "Q1.5  Top of scene - gobos in  — fading 62%"

# number, label, fade
CUES = [
    ("1", "Preset - warm wash", "2.0s"),
    ("1.5", "Top of scene - gobos in", "3.0s"),
    ("2", "Duet - sides in, FOH out", "4.0s"),
    ("2.5", "Sweep - sides across the deck", "6.0s"),
    ("3", "Blackout", "1.5s"),
]
CURRENT_ROW = 1

PLAY_ICON = r"G:\Unreal engine\UE_5.9\Engine\Content\Editor\Slate\Icons\icon_playInSelectedViewport_16x.png"


def canvas_color(value):
    return System.Drawing.Color.FromArgb(255, value[0], value[1], value[2])


def draw_text(graphics, text, x, y, size, color, bold=False):
    style = System.Drawing.FontStyle.Bold if bold else System.Drawing.FontStyle.Regular
    font = System.Drawing.Font("Segoe UI", size, style, System.Drawing.GraphicsUnit.Pixel)
    graphics.DrawString(text, font, System.Drawing.SolidBrush(canvas_color(color)), float(x), float(y))
    font.Dispose()


def draw_cell(graphics, x, y, width, height, color):
    graphics.FillRectangle(System.Drawing.SolidBrush(canvas_color(color)), int(x), int(y), int(width), int(height))


def draw_button(graphics, x, y, width, height, label, primary):
    draw_cell(graphics, x, y, width, height, (92, 92, 100) if primary else (58, 58, 64))
    draw_cell(graphics, x + 1, y + 1, width - 2, height - 2, (32, 32, 36))
    draw_text(graphics, label, x + 9, y + 5, 13, (240, 240, 240), bold=primary)


def main():
    mockup = unreal.load_class(None, "/Script/CueStackEditorMockup")
    unreal.log(f"mockup loader present: {mockup is not None}")


import clr  # noqa: E402

clr.AddReference("System.Drawing")


def composite():
    render = System.Drawing.Image.FromFile(
        unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir() + RENDER_OUT))
    panel = System.Drawing.Bitmap(PANEL_WIDTH, render.Height)
    graphics = System.Drawing.Graphics.FromImage(panel)
    graphics.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit

    background = (30, 30, 33)
    draw_cell(graphics, 0, 0, PANEL_WIDTH, render.Height, background)

    draw_text(graphics, "Cue Stack  ·  " + SHOW_NAME, 12, 10, 14, (230, 230, 230), bold=True)
    draw_cell(graphics, 8, 32, PANEL_WIDTH - 16, 1, (60, 60, 64))

    x = 12
    for label, primary in TITLE_BUTTONS:
        draw_button(graphics, x, 44, 62, 26, label, primary)
        x += 68
    draw_text(graphics, "[x] Send to rig", 250, 50, 12, (200, 200, 200))
    draw_text(graphics, "Load show", 380, 50, 12, (170, 190, 230))

    draw_text(graphics, STATUS, 12, 82, 12, (240, 200, 90))
    draw_cell(graphics, 8, 104, PANEL_WIDTH - 16, 1, (60, 60, 64))

    row_y = 114
    for index, (number, label, fade) in enumerate(CUES):
        if index == CURRENT_ROW:
            draw_cell(graphics, 6, row_y - 2, PANEL_WIDTH - 12, 22, (48, 44, 30))
            graphics.DrawImage(System.Drawing.Image.FromFile(PLAY_ICON), int(PANEL_WIDTH - 34), row_y + 1, 16, 16)
        color = (240, 190, 70) if index == CURRENT_ROW else (175, 175, 175)
        draw_text(graphics, f"{number:<5} {label}", 14, row_y, 13, color, bold=index == CURRENT_ROW)
        draw_text(graphics, fade, 372, row_y, 12, color)
        row_y += 24

    graphics.Dispose()

    output = System.Drawing.Bitmap(render.Width + PANEL_WIDTH, render.Height)
    out_graphics = System.Drawing.Graphics.FromImage(output)
    out_graphics.DrawImage(render, 0, 0)
    out_graphics.DrawImage(panel, render.Width, 0)
    out_graphics.Dispose()

    target = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir() + "Screenshots/01_editor_preview.png")
    output.Save(target, System.Drawing.Imaging.ImageFormat.Png)
    unreal.log("Wrote " + target)


composite()
