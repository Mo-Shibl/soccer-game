# Soccer Stage 1

## Implemented

- 2D soccer pitch with goals, border lines, centre line, and goal boxes.
- Five red discs and five blue discs controlled by alternating turns.
- Mouse aim and drag shooting; shot direction is away from the mouse.
- Disc motion, friction, stopping, wall rebounds, disc-to-disc collisions, and mass-based ball collisions.
- Window resizing with letterboxing so the pitch keeps its proportions.
- Goals increase the red or blue score and reset all pieces to their starting positions.

## Controls

- Left-click a disc from the current team to select it.
- Drag and release to shoot. Dragging away from the disc gives it a stronger shot.

## Download and contribute

Clone the repository with GitHub CLI (sign in first with `gh auth login`):

```bash
gh repo clone Mo-Shibl/soccer-game
cd soccer-game
```

Alternatively, download a ZIP from the repository's **Code** menu on GitHub. Since this repository is private, you must have access and be signed in.

After editing files in the cloned repository, save and push your changes:

```bash
git add .
git commit -m "Describe your changes"
git push
```