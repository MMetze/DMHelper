# DMHelper

**Put the map on the screen. Keep the secrets on your laptop.**

DMHelper is a free desktop virtual tabletop for game masters who play in person. It has two windows. The Player's Window goes on a TV, monitor or projector and shows only what you choose. Your own window holds the notes, hidden monsters and hit points.

**[Download DMHelper](https://dm-helper.itch.io/dm-helper)** for Windows, macOS or Linux (beta). No account needed.

## What it does

- Still and animated battle maps, with fog of war that lifts as the party explores
- Initiative, hit points and conditions in one list, with monsters hidden until the party finds them
- Area effects that roll saving throws for everyone caught inside
- A locked grid, so real miniatures fit the squares on a flat TV
- Adventures, maps, characters, notes and sound in one campaign tree
- A searchable bestiary that you can add your own monsters to
- Import for public D&D Beyond characters
- D&D 5e (2014 and 2024), D&D 3.5e, AD&D 2e and Daggerheart, or your own rules

DMHelper is made for playing around a real table. It doesn't host online games. Your campaigns are files on your own computer.

## Getting started

1. Download and install DMHelper.
2. On the welcome page, choose **Open the Sample Campaign**.
3. Drag the Player's Window to your second screen, click inside it and press <kbd>F</kbd> for full screen.

The *Getting Started* guide builds a small adventure with you in about 25 minutes, and the *User's Guide* covers everything else. Both come with the app: open them from the welcome page or the **DMHelper** tab.

## Help and feedback

Questions, ideas and bug reports are welcome on [Discord](https://discord.gg/C7zPKBp) and [r/DMHelper](https://www.reddit.com/r/DMHelper). You can also visit [dm-helper.com](https://www.dm-helper.com/) or write to <info@dm-helper.com>.

DMHelper is free. If you'd like to support its development, you can join the [Patreon](https://www.patreon.com/dmhelper) or pay what you want on itch.io.

## Maintainer

DMHelper is developed and maintained by **Craig Turner** ([@dm-helper](https://github.com/dm-helper) on GitHub), with help from [contributors](https://github.com/MMetze/DMHelper/graphs/contributors).

## Building from source

DMHelper is written in C++17 with Qt 6 and built with CMake. The VLC libraries it needs are in the repository. CMake downloads one more component, [MediaMTX](https://github.com/bluenviron/mediamtx), when it configures the project.

On every platform, install Qt with the additional libraries **Qt Multimedia**, **Qt Image Formats** and **Qt WebSockets**.

### Windows

You need Visual Studio 2022 or later with the C++ desktop tools, and Qt 6.10.3 (MSVC 2022) with Ninja, installed in `C:\Qt`. The presets expect that location.

Open the **x64 Native Tools Command Prompt** and run:

```bat
git clone https://github.com/MMetze/DMHelper.git
cd DMHelper\DMHelper\src
cmake --preset windows-x64-release
cmake --build --preset windows-x64-release
```

The result is `DMHelper\out\build\windows-x64-release\DMHelper.exe`, with everything it needs beside it.

For Windows on ARM, use the ARM64 tools prompt and the `windows-arm64-release` preset. To run the tests:

```bat
ctest --test-dir ..\out\build\windows-x64-release --output-on-failure
```

### macOS

You need Xcode, CMake and Qt 6.10.3 in `~/Qt`. From the `DMHelper` folder inside the repository, run the script for your Mac:

```bash
bash buildanddeploy_macosarm_cmake.sh   # Apple silicon
bash buildanddeploy_macos64_cmake.sh    # Intel
```

The app is created in `bin-macosarm` or `bin-macos64`.

### Linux (beta)

You need an x86_64 system with `apt` (the automated build uses Ubuntu 24.04) and Qt 6.6.0 in `~/Qt`. The script installs the other packages with `sudo apt-get`. From the top of the repository:

```bash
export CMAKE_PREFIX_PATH="$HOME/Qt/6.6.0/gcc_64"
bash DMHelper/build-linux.sh
```

Then start the app with `./DMHelper.sh` in the `build-release` folder.

## Repository layout

| Folder | Contents |
|---|---|
| `DMHelper/src` | The application |
| `DMHelper/src/doc-src` | Markdown sources of the guides |
| `DMHelperShared` | Code that the application is also built from |
| `DMHelper-Backend`, `DMHelperClient`, `DMHelperTest` | Archived, no longer developed |

## Licence

DMHelper is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.

DMHelper is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

The full text is in [LICENSE](LICENSE). Third-party components, artwork and game content have their own licences: see [THIRD-PARTY-NOTICES.txt](DMHelper/src/THIRD-PARTY-NOTICES.txt) and **About** in the app.

DMHelper is unofficial Fan Content permitted under the Fan Content Policy. Not approved/endorsed by Wizards. Portions of the materials used are property of Wizards of the Coast. ©Wizards of the Coast LLC.
