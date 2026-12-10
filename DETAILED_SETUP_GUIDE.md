# Detailed Step-by-Step Setup & Run Guide (C++ MSVC & Python OpenGL)

This guide walks through setting up and running **Jatiyo Sriti Shoudho (OpenGL 3D Scene)** from scratch on Windows 10/11 for **both** versions in this repository:
- **Part A:** C++17 Version using **MSVC (Visual Studio)** + **CMake** + **vcpkg** + **FreeGLUT**
- **Part B:** Python Version (`version_python/`) using **PyOpenGL** + **FreeGLUT**

---

## Part A: Running the C++ Version with MSVC (Visual Studio)

### Step 1: Install Required Tools
1. **Install Git for Windows**
   - Download from [https://git-scm.com/download/win](https://git-scm.com/download/win) and install with default options.
2. **Install Visual Studio 2022 or 2026 (Community Edition is free)**
   - Download from [https://visualstudio.microsoft.com/](https://visualstudio.microsoft.com/).
   - In **Visual Studio Installer**, select the workload:
     - **`Desktop development with C++`**
   - Under *Installation details* on the right side, verify these components are checked:
     - `MSVC v143` (or `v145`) C++ x64/x86 build tools
     - `Windows 11 SDK` (or `Windows 10 SDK`)
     - `C++ CMake tools for Windows`
   - Click **Install** and restart if prompted.

### Step 2: Install vcpkg and FreeGLUT (One-Time Setup)
Open **PowerShell** and run the following commands one by one:

```powershell
# 1. Create a dev folder and clone vcpkg
New-Item -ItemType Directory -Force -Path C:\dev
cd C:\dev
git clone https://github.com/microsoft/vcpkg.git

# 2. Bootstrap vcpkg
cd C:\dev\vcpkg
.\bootstrap-vcpkg.bat

# 3. Install 64-bit FreeGLUT for MSVC
.\vcpkg.exe install freeglut:x64-windows
```

**Verify FreeGLUT installed properly:**
```powershell
Test-Path C:\dev\vcpkg\installed\x64-windows\include\GL\freeglut.h
Test-Path C:\dev\vcpkg\installed\x64-windows\bin\freeglut.dll
```
Both commands should print `True`.

*(Optional but recommended)* Set the `VCPKG_ROOT` environment variable so CMake finds vcpkg automatically even if you installed it outside `C:\dev\vcpkg`:
```powershell
[Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\dev\vcpkg", "User")
```
Close and reopen PowerShell after setting an environment variable.

### Step 3: Clone (or Navigate to) the Project
If cloning fresh from GitHub:
```powershell
cd C:\dev
git clone <YOUR_GITHUB_REPO_URL> OpenGLApp
cd C:\dev\OpenGLApp
```
If you already have the folder locally:
```powershell
cd C:\dev\OpenGLApp
```

### Step 4: Configure the Project with CMake (MSVC Generator)
Open **Developer PowerShell for VS 2022** (or **Developer PowerShell for VS 2026**) from the Start Menu, then navigate to `C:\dev\OpenGLApp`.

> **Tip:** Build into a dedicated `build_msvc` folder so it never conflicts with any previous MinGW `build` folder.

Run the command matching your Visual Studio version:

- **Visual Studio 2022:**
  ```powershell
  cmake -B build_msvc -S . -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE="C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake"
  ```
- **Visual Studio 2026 (VS 18):**
  ```powershell
  cmake -B build_msvc -S . -G "Visual Studio 18 2026" -A x64 -DCMAKE_TOOLCHAIN_FILE="C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake"
  ```

Look for `-- Build files have been written to: C:/dev/OpenGLApp/build_msvc` at the end.

### Step 5: Build the C++ Executable
Choose **Release** (recommended for maximum framerate) or **Debug**:

```powershell
# Release build (fastest)
cmake --build build_msvc --config Release

# OR Debug build (with debug symbols)
cmake --build build_msvc --config Debug
```

During the build, vcpkg automatically copies `freeglut.dll` (Release) or `freeglutd.dll` (Debug) into the output directory alongside `OpenGLApp.exe`.

### Step 6: Run the C++ Application
```powershell
# Run Release build
.\build_msvc\Release\OpenGLApp.exe

# OR run Debug build
.\build_msvc\Debug\OpenGLApp.exe
```

### Alternative: Build & Run Inside the Visual Studio IDE
1. After Step 4, open `C:\dev\OpenGLApp\build_msvc\OpenGLApp.sln` (or `.slnx`) in Visual Studio.
2. In **Solution Explorer**, right-click **`OpenGLApp`** -> click **Set as Startup Project**.
3. In the top toolbar, set Configuration to **`Release`** (or **`Debug`**) and Platform to **`x64`**.
4. Press **`Ctrl + F5`** to build and run (or **`F5`** to run with the debugger).

### C++ / MSVC Troubleshooting
| Problem | Cause | Exact Fix |
|---|---|---|
| `'cmake' is not recognized` | Standard PowerShell doesn't add VS CMake to `PATH` | Open **Developer PowerShell for VS** from the Start Menu, or run VS's CMake directly (e.g. `& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" ...`). |
| `LNK1104: cannot open file '...OpenGLApp.exe'` or `ld returned 5` | An older `OpenGLApp.exe` window is still running and locking the binary | Close the open `OpenGLApp` window and re-run `cmake --build`. |
| `Could not find FreeGLUT` | vcpkg toolchain wasn't passed or `freeglut:x64-windows` wasn't installed | Run `C:\dev\vcpkg\vcpkg.exe install freeglut:x64-windows` and pass `-DCMAKE_TOOLCHAIN_FILE="C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake"`. |
| `freeglut.dll was not found` when launching `.exe` | DLL wasn't copied next to the `.exe` | Copy `C:\dev\vcpkg\installed\x64-windows\bin\freeglut.dll` (or `debug\bin\freeglutd.dll`) into the same folder as `OpenGLApp.exe`. |
| `CMakeCache.txt generator mismatch` | Mixing MinGW and MSVC inside the same `build` folder | Delete the old build directory or use a fresh `-B build_msvc` folder. |

---

## Part B: Running the Python Version with PyOpenGL (`version_python/`)

You can run the Python version with **either** standard Windows Python (`python.org`) **or** MSYS2 MinGW64 Python. Follow **Path 1** (recommended for most users) or **Path 2** (if you use MSYS2).

---

### Path 1: Standard Windows Python + Virtual Environment (Recommended)

#### Step 1: Install 64-Bit Python
1. Download Python 3.11, 3.12, or 3.13 (64-bit Windows installer) from [https://www.python.org/downloads/](https://www.python.org/downloads/).
2. On the first installer screen, check **`[x] Add python.exe to PATH`**.
3. Open a new PowerShell window and verify:
   ```powershell
   python --version
   python -c "import platform; print(platform.architecture())"
   ```
   Confirm it reports `('64bit', 'WindowsPE')`.

#### Step 2: Create a Virtual Environment (`.venv`)
From the project root `C:\dev\OpenGLApp`:
```powershell
cd C:\dev\OpenGLApp
python -m venv .venv
```

#### Step 3: Install `PyOpenGL` Inside `.venv`
> **Important:** Always install using `.venv\Scripts\python.exe -m pip` (or activate `.venv` first) so `PyOpenGL` lands inside `.venv` rather than a different global Python!

```powershell
& C:\dev\OpenGLApp\.venv\Scripts\python.exe -m pip install --upgrade pip
& C:\dev\OpenGLApp\.venv\Scripts\python.exe -m pip install PyOpenGL
```
*(Optional speedup on Python 3.9–3.12: you can also run `pip install -r version_python\requirements.txt` to include `PyOpenGL-accelerate`. On newer Python versions like 3.13/3.14 without prebuilt wheels, `PyOpenGL` alone works completely fine—no `numpy` or `Pillow` needed.)*

**Verify `PyOpenGL` is installed in `.venv`:**
```powershell
& C:\dev\OpenGLApp\.venv\Scripts\python.exe -c "import OpenGL; print('PyOpenGL version:', OpenGL.__version__)"
```

#### Step 4: Place the 64-Bit `freeglut.dll` in `version_python\`
On Windows, PyOpenGL requires the native 64-bit `freeglut.dll` to open a GLUT window and render GLUT primitives.

- **If you installed vcpkg (from Part A):**
  ```powershell
  Copy-Item C:\dev\vcpkg\installed\x64-windows\bin\freeglut.dll C:\dev\OpenGLApp\version_python\freeglut.dll
  ```
- **If you do NOT have vcpkg:**
  1. Download the prebuilt FreeGLUT Windows package from [https://www.transmissionzero.co.uk/software/freeglut-devel/](https://www.transmissionzero.co.uk/software/freeglut-devel/) (MSVC package).
  2. Extract the archive and copy `freeglut\bin\x64\freeglut.dll` into `C:\dev\OpenGLApp\version_python\freeglut.dll`.

**Verify the DLL is in place:**
```powershell
Test-Path C:\dev\OpenGLApp\version_python\freeglut.dll
```
*(Because `.gitignore` ignores `*.dll`, this local DLL will never pollute your Git commits.)*

#### Step 5: Run the Python App
Run directly using `.venv`'s Python:
```powershell
cd C:\dev\OpenGLApp\version_python
& C:\dev\OpenGLApp\.venv\Scripts\python.exe main.py
```

Or activate `.venv` first and run `python main.py`:
```powershell
cd C:\dev\OpenGLApp
.\.venv\Scripts\Activate.ps1
cd version_python
python main.py
```

---

### Path 2: Using MSYS2 MinGW64 Python
If your system `python` is MSYS2 MinGW64 (`C:\msys64\mingw64\bin\python.exe`):
1. Open the **MSYS2 MINGW64** terminal and install PyOpenGL + FreeGLUT via `pacman`:
   ```bash
   pacman -S mingw-w64-x86_64-python-pyopengl mingw-w64-x86_64-freeglut
   ```
2. Copy 64-bit `freeglut.dll` into `version_python\` (in PowerShell):
   ```powershell
   Copy-Item C:\dev\vcpkg\installed\x64-windows\bin\freeglut.dll C:\dev\OpenGLApp\version_python\freeglut.dll
   ```
3. Run:
   ```powershell
   cd C:\dev\OpenGLApp\version_python
   python main.py
   ```

---

### Python / PyOpenGL Troubleshooting
| Problem | Cause | Exact Fix |
|---|---|---|
| `ModuleNotFoundError: No module named 'OpenGL'` | `PyOpenGL` is not installed in the exact Python interpreter you ran (e.g. `.venv` only has `pip`) | Run `& C:\dev\OpenGLApp\.venv\Scripts\python.exe -m pip install PyOpenGL`, then launch using that same `.venv\Scripts\python.exe`. |
| `OpenGL.error.NullFunctionError: Attempt to call an undefined function glutInit` | `freeglut.dll` is missing, not in `version_python\`, or 32-bit vs 64-bit mismatch | Copy **64-bit** `freeglut.dll` into `C:\dev\OpenGLApp\version_python\freeglut.dll` and run `main.py` from inside `version_python\`. |
| PowerShell blocks `Activate.ps1` (`running scripts is disabled`) | Default Windows PowerShell execution policy | Run `Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass` in PowerShell, or invoke `.venv\Scripts\python.exe` directly without activating. |
| VS Code "Run Python File" uses the wrong interpreter | VS Code hasn't selected `.venv` | Press `Ctrl+Shift+P` -> **Python: Select Interpreter** -> choose `.\.venv\Scripts\python.exe`. |
| Lower FPS in Python vs C++ | Immediate-mode Python calls have interpreter overhead | Toggle `-` (Textures) or `=` (Extra Details) selectively, or run the compiled C++ **Release** build for full 60+ FPS. |

---

## Part C: Quick Controls Verification (Both Versions)

Once the window opens, verify everything works:
1. **Look around:** Hold **`Arrow Keys`** (`↑` `↓` `←` `→`) or **Left-Click + Drag** mouse.
2. **Walk & Climb:** Use **`W A S D`** to walk, **`Shift`** to sprint, and **`Space`** to jump; walk up the 14 beveled monument stairs to the base of the 7 wings.
3. **Free-Fly & Orbit:** Press **`V`** (or **`1` / `2`**) to switch between **1st-Person Walk** and **Free-Fly** (`E`/`Q` up/down); press **`F`** for clockwise orbit pan.
4. **Day/Night Cycle:** Hold **`O`** (rewind) or **`P`** (fast-forward) to watch sunrise, midday, sunset, starry night, and warm monument uplights; press **`L`** to toggle auto-cycle.
5. **Toggles (all OFF by default):**
   - Press **`-`** to toggle procedural brick, grass, and marble textures.
   - Press **`=`** to toggle the surrounding lake moat, bridge with second pool, trees, palms, glowing bollards, benches, and gate pylons.
   - Press **`0`** to toggle traditional Bengali ceremonial flower wreaths & scattered petals at the monument base.
   - Press **`I`** to show/hide the HUD and **`H`** to view the in-app controls list.
   - Press **`R`** to reset position/camera/time, or **`Esc`** to quit.
