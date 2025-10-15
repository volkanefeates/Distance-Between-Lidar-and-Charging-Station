In this project, data obtained from a LIDAR sensor is read from a file and various geometric analyses are performed on those points. The goal is to read and filter the provided file, detect lines from the points, compute intersections of those lines, select line-pair intersections by angle criteria, and calculate the distance between the resulting points and the robot's position. All of these steps are also visualized.

Features

1 - TOML File Converter
We convert LIDAR data from a TOML file into a standard project-specific data format. The conversion is implemented without a third-party TOML library to keep dependencies minimal and retain control over parsing behavior.

2 - Line Detection
Lines are detected by analyzing geometric relations between points. Techniques such as RANSAC or PCA are suitable for this task; the implementation groups candidate points that lie on the same line and computes a robust line equation for each group. By convention, a line is recognized when at least eight collinear points are identified.

3 - Intersection Analysis
Detected lines are tested for intersections. For every pair of lines that intersect, the intersection point is computed and recorded for downstream analysis.

4 - Angle Calculation
Angles between intersecting lines are computed. Line pairs that meet specific angular criteria (for example, 60 degrees or greater) are selected for further processing. This enables detection of inclined features such as charging-station geometry.

5 - Distance to Charging Station
For the selected intersections, the Euclidean distance from the robot's reference position to the intersection point is computed. Angle information is used to filter and validate candidate charging-station locations.

Main
All the modules described above are integrated within the main program to produce the final output and visualizations.

Using vcpkg with this project (Professional guide)

This project supports using `vcpkg` to manage native dependencies. The instructions below are written for Windows (PowerShell). There are two recommended workflows: (A) include `vcpkg` as a Git submodule in the repository (preferred for reproducible builds), or (B) install and use `vcpkg` independently on each developer/machine.

Prerequisites

- Visual Studio with the "Desktop development with C++" workload or equivalent MSVC build tools.
- Git and PowerShell.

A) Recommended: Add `vcpkg` as a Git submodule (for repository maintainers)

1. From the repository root, add `vcpkg` as a submodule:

```powershell
cd C:\path\to\repo
git submodule add https://github.com/microsoft/vcpkg.git vcpkg
git commit -m "Add vcpkg as submodule"
git push
```

2. Optionally pin `vcpkg` to a specific commit or tag to ensure reproducible builds:

```powershell
cd vcpkg
git checkout <tag-or-commit>
cd ..
git add vcpkg
git commit -m "Pin vcpkg to <tag-or-commit>"
git push
```

When `vcpkg` is included as a submodule, consumers should clone the repository using the following command to ensure submodules are fetched:

```powershell
git clone --recurse-submodules https://github.com/volkanefeates/Distance-Between-Lidar-and-Charging-Station.git
```

If a user has already cloned the repo without submodules, they can initialize them later:

```powershell
git submodule update --init --recursive
```

Moving files / What to do if paths changed

The short, practical guide below should be followed after moving project files or changing the repository layout. Commands are PowerShell commands; they help to reconfigure the project, resolve CMake cache issues, and make VS Code tasks portable.

1. Verify the folder you moved

- First, note where you moved which folder (for example `LidarProject` -> `src\LidarProject`). This information is needed to update `cmake -S`/`-B` and `.vscode/tasks.json`.

2. Clean the build cache (required and safe)

- Why: CMakeCache and CMakeFiles may contain old absolute paths; these cause confusing CMake errors.

```powershell
cd C:\Users\volkan\Desktop\proje1\Distance-Between-Lidar-and-Charging-Station
Remove-Item -Recurse -Force .\LidarProject\build
```

If you moved `LidarProject` to a different location, remove the `build` subfolder under the new location instead of `.\LidarProject\build`.

3. Reconfigure and build with CMake

- If you use vcpkg, explicitly supply the toolchain file and the target triplet:

```powershell
cd LidarProject
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE=..\vcpkg\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
```

Note: If `LidarProject` is in a different path, change `-S` and `-B` accordingly (for example `-S src\LidarProject -B src\LidarProject\build`).

4. Make VS Code tasks portable

- Replace absolute toolchain paths in `.vscode\tasks.json` with `${workspaceFolder}`. Example:

```jsonc
"-DCMAKE_TOOLCHAIN_FILE=${workspaceFolder}/LidarProject/vcpkg/scripts/buildsystems/vcpkg.cmake"
```

If the project is in a different folder, update the path to match (`${workspaceFolder}/src/LidarProject/...`).

5. Ignore IDE/build artifacts in the repo

- Add the following to `.gitignore` and remove any already-tracked build or editor files from the index:

```powershell
# add to .gitignore (example)
LidarProject/build/
.vscode/

# remove from git index (leave files locally)
git rm -r --cached LidarProject/build
git rm -r --cached .vscode
git add .gitignore
git commit -m "Ignore build artifacts and editor settings"
git push origin main
```

6. Optionally search and fix old absolute paths (useful)

```powershell
Select-String -Path * -Pattern "C:\\Users\\volkan\\Desktop\\proje1" -SimpleMatch -List
```

Edit any files that contain outdated absolute paths (for example `.vscode\tasks.json` or project settings files).

7. vcpkg / dependency checks

- If you moved `vcpkg` or are running on a fresh machine for the first time:

```powershell
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg.exe install sfml:x64-windows
```

8. (Optional, invasive) Remove history with a rewrite

- This is an invasive operation that changes commit hashes. Use `git-filter-repo` or BFG and coordinate with teammates; everyone will need to reclone.

---

Short note — what I did (actions I applied on the repo)

- I added a `.gitignore` entry and ignored typical build files and `.vscode/`.
- I updated the absolute toolchain path in `.vscode/tasks.json` to use `${workspaceFolder}`.
- I removed `LidarProject/build`, checked vcpkg bootstrap and SFML, and then configured and started a Release build with CMake.

If you want, I can add a short "How to build" snippet at the top of this README with a copy-paste workflow. Say "add" and I'll include it.

Alternative: Install `vcpkg` separately (developer machines)

1. Clone `vcpkg` to any local folder (for example `C:\tools\vcpkg`) and bootstrap it:

```powershell
cd C:\tools
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
```

2. When configuring the project with CMake, point to the `vcpkg` toolchain file using `-DCMAKE_TOOLCHAIN_FILE`. From the `LidarProject` directory:

```powershell
cd LidarProject
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

If you installed `vcpkg` in a global location (for example `C:\tools\vcpkg`), update the `-DCMAKE_TOOLCHAIN_FILE` path accordingly:

```powershell
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=C:/tools/vcpkg/scripts/buildsystems/vcpkg.cmake
```

C) Using vcpkg manifests (optional)

- If this project includes a `vcpkg.json` manifest file, developers can use vcpkg manifest mode to automatically install the exact package set defined by the project. In manifest mode the typical flow is:

```powershell
# from the vcpkg folder
vcpkg install --triplet x64-windows
# or let CMake trigger manifest-driven install by supplying the toolchain file as above
```

Common issues and troubleshooting

- cl.exe or MSVC not found: Ensure Visual Studio with C++ workload is installed and that you open a Developer PowerShell or have the build tools on PATH.
- Submodule errors: run `git submodule update --init --recursive` to fetch missing submodules.
- Bootstrap failures: run PowerShell as Administrator if there are permission-related issues, and verify required build tools are installed.

Quick copy-paste workflow (recommended for new developers)

```powershell
# clone (with submodules) or run submodule init if already cloned
git clone --recurse-submodules https://github.com/volkanefeates/Distance-Between-Lidar-and-Charging-Station.git
cd Distance-Between-Lidar-and-Charging-Station

# bootstrap vcpkg (when vcpkg is included as submodule)
cd vcpkg
.\bootstrap-vcpkg.bat
cd ..

# configure and build the project
cd LidarProject
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

If you prefer not to include `vcpkg` in the repository, replace the `-DCMAKE_TOOLCHAIN_FILE` path with your local `vcpkg` installation path.

---

If you want, I can add a concise "How to build" snippet at the top of this README that contains the quick workflow above as a copy-paste snippet. Reply with "add" and I'll insert it.
In this project, data obtained from the LIDAR sensor will be read from a file, and various geometric analyses will be performed on these points. The goal is to read and filter the given file, identify lines from the given points, find the intersection points of these lines, and calculate the intersection points of line pairs with specific angles and the distance between these points and the robot's position. All of these processes will also be displayed graphically.

1 - Toml File Converter
We convert LIDAR data from a TOML file into a standard, project-specific data format. This conversion is implemented without using third-party TOML libraries to keep dependencies minimal and maintain control over parsing behavior.

2 - Line Detection
Lines are detected by analysing geometric relationships between points. Techniques such as RANSAC or PCA are suitable for this task; the implementation groups candidate points that lie on the same line and computes a robust line equation for each group. By convention, a line is recognized when at least eight collinear points are identified.

3 - Intersection Analysis
Detected lines are tested for intersections. For each pair of lines that intersect, the intersection point is computed and recorded for downstream analysis.

4 - Angle Calculation
Angles between intersecting lines are computed. Line-pairs that meet specific angular criteria (for example, 60 degrees or greater) are selected for further processing. This enables detection of inclined features such as charging station geometry.

5 - Distance to Charging Station
For the selected intersections, the Euclidean distance from the robot's reference position to the intersection point is computed. Angle information is used to filter and validate candidate charging-station locations.

Main
All modules described above are integrated in the main program to produce the final output and visualisations.

## Using vcpkg with this project (Professional guide)

This project supports using `vcpkg` to manage native dependencies. The instructions below are written for Windows (PowerShell). There are two recommended workflows: (A) include `vcpkg` as a Git submodule in the repository (preferred for reproducible builds), or (B) install and use `vcpkg` independently on each developer/machine.

Prerequisites

- Visual Studio with the "Desktop development with C++" workload or equivalent MSVC build tools.
  +- Git and PowerShell.

* A) Recommended: Add `vcpkg` as a Git submodule (repository maintainers)
*

1. From the repository root, add `vcpkg` as a submodule:

```powershell
cd C:\path\to\repo
+git submodule add https://github.com/microsoft/vcpkg.git vcpkg
+git commit -m "Add vcpkg as submodule"
+git push
+
```

2. Optionally pin `vcpkg` to a specific commit or tag to ensure reproducible builds:

```powershell
cd vcpkg
+git checkout <tag-or-commit>
+cd ..
+git add vcpkg
+git commit -m "Pin vcpkg to <tag-or-commit>"
+git push
+
```

When `vcpkg` is included as a submodule, consumers should clone the repository using the following command to ensure submodules are fetched:

```powershell
git clone --recurse-submodules https://github.com/volkanefeates/Distance-Between-Lidar-and-Charging-Station.git
+
```

If a user has already cloned the repo without submodules, they can initialise them later:

```powershell
git submodule update --init --recursive
+
```

## Moving files / What to do if paths changed

The short, practical guide below should be followed after moving project files or changing the repository layout. Commands are PowerShell commands; they help to reconfigure the project, resolve CMake cache issues, and make VS Code tasks portable.

1. Verify the folder you moved

- First, note where you moved which folder (for example `LidarProject` -> `src\LidarProject`). This information is needed to update `cmake -S`/`-B` and `.vscode/tasks.json`.

2. Clean the build cache (required and safe)

- Why: CMakeCache and CMakeFiles may contain old absolute paths; these cause confusing CMake errors.

````powershell
cd C:\Users\volkan\Desktop\proje1\Distance-Between-Lidar-and-Charging-Station
+Remove-Item -Recurse -Force .\LidarProject\build
+```

If you moved `LidarProject` to a different location, remove the `build` subfolder under the new location instead of `.\LidarProject\build`.

3. Reconfigure and build with CMake
- If you use vcpkg, explicitly supply the toolchain file and the target triplet:

```powershell
cd LidarProject
+cmake -B build -S . -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE=..\vcpkg\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
+cmake --build build --config Release
+```

Note: If `LidarProject` is in a different path, change `-S` and `-B` accordingly (for example `-S src\LidarProject -B src\LidarProject\build`).

4. Make VS Code tasks portable
- Replace absolute toolchain paths in `.vscode\tasks.json` with `${workspaceFolder}`. Example:

```jsonc
"-DCMAKE_TOOLCHAIN_FILE=${workspaceFolder}/LidarProject/vcpkg/scripts/buildsystems/vcpkg.cmake"
````

If the project is in a different folder, update the path to match (`${workspaceFolder}/src/LidarProject/...`).

5. Ignore IDE/build artifacts in the repo

- Add the following to `.gitignore` and remove any already-tracked build or editor files from the index:

````powershell
# add to .gitignore (example)
LidarProject/build/
.vscode/

# remove from git index (leave files locally)
git rm -r --cached LidarProject/build
git rm -r --cached .vscode
git add .gitignore
+git commit -m "Ignore build artifacts and editor settings"
+git push origin main
+```
+

6. Optionally search and fix old absolute paths (useful)

```powershell
Select-String -Path * -Pattern "C:\\Users\\volkan\\Desktop\\proje1" -SimpleMatch -List
+```
+

Edit any files that contain outdated absolute paths (for example `.vscode\tasks.json` or project settings files).

7. vcpkg / dependency checks
- If you moved `vcpkg` or are running on a fresh machine for the first time:

```powershell
cd vcpkg
+.\bootstrap-vcpkg.bat
+.\vcpkg.exe install sfml:x64-windows
+```
+

8. (Optional, invasive) Remove history with a rewrite
- This is an invasive operation that changes commit hashes. Use `git-filter-repo` or BFG and coordinate with teammates; everyone will need to reclone.

---

Short note — what I did (actions I applied on the repo)
- I added a `.gitignore` entry and ignored typical build files and `.vscode/`.
- I updated the absolute toolchain path in `.vscode/tasks.json` to use `${workspaceFolder}`.
- I removed `LidarProject/build`, checked vcpkg bootstrap and SFML, and then configured and started a Release build with CMake.



B) Alternative: Install `vcpkg` separately (developer machines)

-

1. Clone `vcpkg` to any local folder (for example `C:\tools\vcpkg`) and bootstrap it:

```powershell
cd C:\tools
+git clone https://github.com/microsoft/vcpkg.git
+cd vcpkg
+.\\bootstrap-vcpkg.bat
+
````

2. When configuring the project with CMake, point to the `vcpkg` toolchain file using the `-DCMAKE_TOOLCHAIN_FILE` option. From the project `LidarProject` directory:

```powershell
cd LidarProject
+cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake
+
cmake --build build --config Release
+
```

If you installed `vcpkg` in a global location (e.g. `C:\tools\vcpkg`), update the `-DCMAKE_TOOLCHAIN_FILE` path accordingly:

```powershell
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=C:/tools/vcpkg/scripts/buildsystems/vcpkg.cmake
+
```

C) Using vcpkg manifests (optional)

- If this project includes a `vcpkg.json` manifest file, developers can use `vcpkg` manifest mode to automatically install the exact package set defined by the project. In manifest mode the typical flow is:

```powershell
# from the vcpkg folder
+vcpkg install --triplet x64-windows
+
# or let CMake trigger manifest-driven install by supplying the toolchain file as above
+
```

Common issues and troubleshooting

-

* cl.exe or MSVC not found: Ensure Visual Studio with C++ workload is installed and that you open a developer PowerShell/command prompt or have the build tools on PATH.
  +- Submodule errors: run `git submodule update --init --recursive` to fetch missing submodules.
  +- Bootstrap failures: run PowerShell as Administrator if there are permission-related steps, and verify required build tools are installed.

- Quick copy-paste workflow (recommended for new developers)
-

````powershell
# clone (with submodules) or run submodule init if already cloned
+git clone --recurse-submodules https://github.com/volkanefeates/Distance-Between-Lidar-and-Charging-Station.git
+cd Distance-Between-Lidar-and-Charging-Station
+
+# bootstrap vcpkg (when vcpkg is included as submodule)
+cd vcpkg
+.\bootstrap-vcpkg.bat
+cd ..
+
+# configure and build the project
+cd LidarProject
+cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake
+cmake --build build --config Release
+```
+
+If you prefer not to include `vcpkg` in the repository, replace the `-DCMAKE_TOOLCHAIN_FILE` path with your local `vcpkg` installation path.
+
+---
+
+If you want, I can add a small "How to build" section at the top of this README that contains the quick workflow above as a copy-paste snippet. Say "ekle" ve ben ekleyeyim.
+
+




````
