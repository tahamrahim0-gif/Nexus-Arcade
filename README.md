# Nexus Arcade

Three games share one animated launcher built with C++17 and SFML 2.6. Fly through a city skyline in **Super Flap**, play a first-to-three grid match in **Grid Lock**, or share a keyboard for **Hyper Strike**.

![Nexus game selector with a star field and neon grid](docs/screenshots/launcher.jpg)

## Pick a game

Use **↑ / ↓** or hover over a title, then press **Space**. Press **Esc** to return to the launcher. From the Super Flap leaderboard, press Esc once to go back to its menu first.

### Super Flap · 1 player

Click the left half of the start screen, enter a name and press **Enter**. Tap **Space** to climb. Each gap you clear adds to your score. Press **Enter** after a crash to retry, or click the right half of the start screen to see the leaderboard.

![Super Flap against the night skyline](docs/screenshots/flap.jpg)

### Grid Lock · 2 players

Click the left half of the title screen. Type each player's name and press **Enter** after each one. Take turns clicking empty squares. Get three marks in a row to win a round. The first player to win three rounds takes the match.

![Grid Lock with both players on the board](docs/screenshots/grid.jpg)

### Hyper Strike · 2 players

Press **Enter** to start, then enter both names separately. The left player moves with **W / S** and the right player uses **O / L**. The first to five goals wins. Press **Shift** at the menu or after a match to view the leaderboard.

![Hyper Strike with two players on the pitch](docs/screenshots/strike.jpg)

## Build on Windows

1. Install a MinGW-w64 C++ compiler and add its `bin` directory to PATH. Download the matching compiler and architecture build of [SFML 2.6.1](https://www.sfml-dev.org/download/sfml/2.6.1/).
2. Extract SFML to `C:\SFML-2.6.1` or set `SFML_ROOT` to the folder containing `include`, `lib` and `bin`.
3. Extract this repository and double-click **play.bat**. It compiles the launcher and starts it from the project folder.

## Build on Linux

Install a C++17 compiler, CMake 3.16 or later and the SFML 2.6 development package. Run from the repository root.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cd build
./NexusArcade
```

For a custom SFML installation, add `-DSFML_DIR=/path/to/SFML/lib/cmake/SFML` to the configure command and make sure the shared libraries are on the runtime library path.

## Files and local scores

- [src/main.cpp](src/main.cpp) contains the launcher and all three games.
- [assets](assets/) contains the images, fonts and audio loaded at runtime. Keep this directory in the working directory when starting the executable.
- Super Flap and Hyper Strike save scores in `highscores.txt` and `pong_leaderboard.txt` in the working directory. These files stay local.

The screenshots were captured from a Linux build. The supplied artwork, audio and fonts retain their respective owners' rights. Check permissions before redistributing them.
