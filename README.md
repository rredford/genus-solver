# Note this was made entirely by LLM. It have been tested and works well, but be aware.

# Genus solver for X11

![A chair with four holes turning into a ball with tunnels, then a flat disc](docs/steps.png)

Counts the holes in a 3D model, then shows, step by step, how it turns into a ball with straight tunnels and finally a flat disc, without the hole count ever changing.

Written in C++ with plain Xlib. No toolkit and no OpenGL.

## Build

    sudo apt install g++ make libx11-dev      # Debian, Ubuntu
    sudo dnf install gcc-c++ make libX11-devel # Fedora
    make
    ./genus-solver

## Use

    ./genus-solver                 # opens on the hole in a hole in a hole
    ./genus-solver rings3          # a built-in shape: see --help
    ./genus-solver mug12           # a mug with 12 handles, mug0 to mug30
    ./genus-solver model.stl       # your own STL or OBJ file
    ./genus-solver model.stl --check --out last.stl   # no window: solve, print the genus of every step

| Input | Does |
|---|---|
| Drag, wheel | Turn, zoom |
| Space | Play or pause |
| Left, Right, Home, End | Step through |
| Drop a file on the window | Open an STL or OBJ from your file manager |
| O | Browse for a file. Type to search, Enter or double click opens, Backspace goes up, pasted paths work too |
| S | Save the step on screen as an STL, 60 mm across, in the folder you started from |
| M | Carry on from the disc to a mug, one handle per hole. Genus 0 makes a cup |
| V | Export the playback as a video |
| T | Settings: background, glass, play speed, steps, simplify, one tunnel at a time, ending, video size |
| C | Tunnel colours |
| G | Glass: automatic, always on, always off. It stays as you set it |
| R | Play backwards |
| N | Morph into another model. Press again to switch it off |
| W | Wires: both, inside only, outside only, off. Also in the settings. Orange, outside, runs through the empty space and all the holes, and follows the tunnels until the ball is pressed flat. White, inside, is what holds the solid together: a ring round every hole, all tied to the deepest point. It is shown in the opening picture |
| 1 to 9, 0, -, = | Built-in shapes |
| Q or Esc | Quit |

## Video

Turn the model to the view you want and press V. The film keeps that viewpoint, plays every step at the speed in the settings, and ends with a full turn. It is saved in the folder you started from.

With `ffmpeg` installed you get an .mp4. Without it the program writes an .avi itself, which is larger. Films can also be made without a window:

    ./genus-solver chair --make-mug --video chair.mp4 --background 101318 --glass on

`--help` lists size, viewpoint, captions and speed. Settings made in the window are kept in `~/.config/genus-solver.conf`.

## Route settings

These change the route itself, so the model is solved again when you switch them. On the command line they are `--steps 1..4`, `--one-by-one`, `--no-simplify` and `--strip`. `--wires`, `--wires outside` or `--wires inside` shows the wires in a video.

- **Steps**: two, three or four times as many steps for the same motion. It lasts as long as before and moves more smoothly. Solving takes longer. Videos then run at 60 pictures a second.
- **Simplify bumps, pockets and slots first**: a part that only sticks out slides back into the body, tip first, and a slot between two holes fills up, before anything melts. Only parts that can go completely, without touching a hole, are treated this way. A long arm with holes only at its end shortens instead, and the end rides along with its holes.
- **Strip down to rings and wires**: takes away everything that is not needed to hold the holes, so the model turns into a frame before it melts. Good to look at, but not always the tidiest route.
- **Straighten and line up one at a time**: one tunnel moves while the others wait. If some are in each other's way, those move together, and the caption says so.

Very long films are partly kept in unnamed temporary files in /var/tmp, which vanish when the program ends.

## Morph into another model

Press N, then open or drop a file, or click a shape. Both models are solved, one after the other. The first one then runs forwards to the disc, and the second one runs backwards from it. Both need the same number of holes, and both have to reach the disc, so a real knot cannot take part. Without a window: `genus-solver a.stl --into b.stl --video film.mp4` (here give a mug its handles yourself, such as `--into mug5`). Add `--reverse` to film any playback backwards; in the settings this is **Backwards**.

## Tangles

When the tunnels are too tangled to be straightened one by one, they first work themselves loose: each pulls itself short, its mouths slide over the ball after it, and all of them keep their distance. What is left is a set of short hoops, which line up as usual.

## Start from a mug

The Mug button starts from a mug. Set the number of handles, 0 to 30, with **−** and **+** beside it, or roll the wheel over it. The mug opens up straight into the disc: its inside fills up, the handles shrink to knobs and lie down, and their holes slide to their places.

In a morph a mug always fits. Whichever end it is on, it takes as many handles as the other model has holes.

## Files with several pieces, and damaged files

- **Several pieces**: the opening picture shows them all, then the others step aside and one is solved. Choose another with the < and > buttons, with [ and ], or with `--piece 2`. They are counted by size.
- **Damaged files**: a surface with tears, or one that crosses itself, has no exact genus. The solver works on a fine copy with the tears sealed, and closes every hole narrower than 1% of the longest side (more if over 30 would be left). The caption says how many were closed.

## Playback

Playback waits at the start until enough steps are ready to run to the end without stopping. The light part of the slider shows how much is ready, and you can drag into it meanwhile.

## Limits

- A clean, closed file with thin walls or small gaps is first copied onto a much finer grid. There it puffs up, without opening or closing any hole, until the solver's own grid can hold it. Two walls never come nearer to each other than a set distance: a gap that narrow, also one the model came with, closes only from an end that is already shut, like a zip, and the narrow neck of a pocket is widened so that the pocket can drain. Files that are not clean and closed skip this, and lose detail finer than about 1/50 of their size.
- A file with several separate pieces is followed by its biggest piece, and the panel says so. Sealed hollows are filled in.
- Up to genus 30. The heavy test (genus 19) needs about 1 GB of memory.
- A knotted shape is measured, not morphed: see below.
- Rings that only look knotted are untangled. A tangled shape with two or more holes that looks knotted from outside is not, unless the normal route can sort it out.
- The fake knot takes about a minute on two processor cores.
- A very tangled shape may still defeat the untangling. The program then says so, and its genus is still right.

## Knotted or not

Before any tunnel moves, the solver tries to prove the shape is knotted, and says which of these it found:

- **Proven knotted.** The loops around an unknotted network form a free group, which has an exact number of twisted labellings mod p. A different number is a proof. For single strands a second test colours the strand with the rotations of an icosahedron. The proof is about the grid copy of your model.
- **Not knotted.** Shown by doing it: the shape reaches the disc.
- **Looks knotted, no proof.** Neither worked.

To untangle a ring, it is shrunk to a rope. A stretch that lies over everything it crosses is lifted and laid down where it crosses less, then the rope relaxes, and so on. Every move is checked so that rope never passes through rope.

## Files

`solver.hpp` is the solver, `rope.hpp` the knot test and the untangling, `fine.hpp` the fine grid and the separate pieces, `stretch.hpp` a fallback that stretches thin parts, `video.hpp` the video files, `browser.hpp` and `files.inc` the file browser and drag and drop, `main.cpp` the window and renderer, `font.h` glyphs of the Inter typeface ([SIL Open Font License 1.1](licenses/Inter-OFL.txt)).

`docs/maze.py` makes test models: a ball with two openings and a random mess of connected tubes inside. It needs Python with numpy, scipy and scikit-image: `python3 docs/maze.py SEED GENUS JUNCTIONS out.stl 0.75`, for example `7 20 21`.

## License

MIT, see [LICENSE](LICENSE). The Inter glyphs in `font.h` are under the [SIL Open Font License 1.1](licenses/Inter-OFL.txt).
