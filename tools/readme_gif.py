#!/usr/bin/env python3
"""Record the README's animations of driving behaviour from a running MULTRA editor.

Usage: python3 -I tools/readme_gif.py <bin dir> <endpoint> <scenes.json> <output dir>

Start the editor first with automation on, for example on Linux without a screen:
    Xvfb :91 -screen 0 1600x1000x24 &
    DISPLAY=:91 build/desktop/bin/multra-desktop --automation readme-gif --data-dir data --recovery defer &
Each scene in scenes.json names a project, a seed, the network point and scale to show (`zoom`: x, y in
metres and pixels per metre, `view.zoom`), the steps to run before recording (`warmup`), the frames and the steps between frames, and the
crop of the window screenshot that holds the canvas (`crop`: left, top, right, bottom in pixels).
Every frame is the editor's own drawing (`view.screenshot`); nothing is drawn by this script. The GIF
plays one frame per `every` steps at the editor's time step, so its speed is stated in the scene's
caption, not assumed.
"""
import json
import pathlib
import subprocess
import sys

from PIL import Image


class Editor:
    def __init__(self, bin_dir, endpoint):
        self.control = str(pathlib.Path(bin_dir) / "multra-control")
        self.endpoint = endpoint
        self.n = 0

    def send(self, command, params=None, guarded=True):
        self.n += 1
        request = {"id": str(self.n), "command": command}
        if params:
            request["params"] = params
        if guarded:
            state = self.send("status", guarded=False)["state"]
            request["documentId"] = state["documentId"]
            request["expectedRevision"] = state["revision"]
        out = subprocess.run([self.control, "--endpoint", self.endpoint, "--timeout", "120000", "--request", "-"],
                             input=json.dumps(request), capture_output=True, text=True)
        response = json.loads(out.stdout)
        if not response.get("ok"):
            raise RuntimeError(f"{command}: {response.get('error')}")
        return response


def record(editor, scene, out):
    frames_dir = out / scene["name"]
    frames_dir.mkdir(parents=True, exist_ok=True)
    editor.send("file.open", {"path": str(pathlib.Path(scene["project"]).resolve()), "discardChanges": True})
    editor.send("simulation.reset", {"seed": str(scene.get("seed", 42))})
    x, y, scale = scene["zoom"]
    editor.send("view.zoom", {"x": x, "y": y, "pixelsPerMetre": scale})
    left = scene["warmup"]
    while left > 0:
        editor.send("simulation.step", {"steps": min(200, left)})
        left -= min(200, left)
    images = []
    for k in range(scene["frames"]):
        editor.send("simulation.step", {"steps": scene["every"]})
        path = frames_dir / f"{k:03d}.png"
        editor.send("view.screenshot", {"path": str(path)})
        image = Image.open(path).convert("RGB").crop(tuple(scene["crop"]))
        if scene.get("width"):
            image = image.resize((scene["width"], round(image.height * scene["width"] / image.width)), Image.LANCZOS)
        images.append(image.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE))
    target = out / f"{scene['name']}.gif"
    images[0].save(target, save_all=True, append_images=images[1:], duration=scene.get("ms", 100), loop=0, optimize=True)
    print(f"{target}: {len(images)} frames, {target.stat().st_size // 1024} KiB")


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    editor = Editor(sys.argv[1], sys.argv[2])
    scenes = json.loads(pathlib.Path(sys.argv[3]).read_text(encoding="utf-8"))
    out = pathlib.Path(sys.argv[4])
    for scene in scenes:
        record(editor, scene, out)


if __name__ == "__main__":
    main()
