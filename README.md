# NuclearRT

NuclearRT is a fast, open-source, cross-platform C++ runtime for Clickteam Fusion 2.5.

![NuclearRT Banner](assets/banner.png)

<p align="center">
    <a href="https://discord.gg/dgEjYe7UQa">
        <img src="https://img.shields.io/badge/Discord-Join%20Server-5865F2?logo=discord&logoColor=white&style=for-the-badge" alt="Discord Server">
    </a>
</p>

> [!CAUTION]
> This project is still in development and is not ready for general use.

## Features
- Faster than the default runtime.
- Provides 64-bit support
- Native Linux & macOS support

## Limitations
- Any missing extension will need to be rewritten.
- Sub-Applications are not supported.

## Usage
Release builds are still not ready. You can build the application manually by following the instructions in the [Development](#development) section.

## Supported Platforms
- Windows
- Linux
- macOS (Intel & Apple Silicon)
- Web
- Switch (Homebrew)

## Supported Backends
- SDL3
- SDL2 (limited support)

## Development

#### Developer Requirements
  - CMake 3.14 or higher
  - .NET 9.0 or higher
  - a C++ compiler, such as Clang, GCC, or MSVC
  - a build system, such as Ninja or Make
  - Git
  - Web:
    - Emscripten
  - Switch:
    - DevkitPro, SDL2 Portlibs


### Building the application
Working on NuclearRT has a bit of a strange workflow. The easiest way to do it is:
1. Clone the repository.
2. Build the [exporter](/exporter): `dotnet build exporter`
3. Create a Symbolic Link for the [exporter](/exporter) from `nuclearrt\exporter\bin\Debug\net9.0-windows` to `Clickteam Fusion 2.5\Data\Runtime\nuclearrt\exporter`
4. Create a Symbolic Link for the base [runtime](/runtime) from `nuclearrt\runtime` to `Clickteam Fusion 2.5\Data\Runtime\nuclearrt\runtime`
5. Build the [plugin](/plugin) with Visual Studio and copy the `nuclearrt.bld` file to `Clickteam Fusion 2.5\Data\Runtime\`

If you make any changes to the exporter:
1. `dotnet build` in the `exporter` directory.
2. Build the application in Fusion.

If you make any changes to the base runtime:
1. Build the application in Fusion.

<details>

<summary>Installing developer toolchain (optional)</summary>

NuclearRT allows you to use tools installed on your system (CMake, C++ compiler, build system) or use the bundled toolchain.

One downside to this is SDL3 will need to be fetched and compiled for every application you build.
To avoid this, you can setup the bundled toolchain that comes with the NuclearRT installer.

1. Run `dotnet run --project builder -- --steps toolchain,prebuilt` to setup the toolchain and prebuilt dependencies. **THIS WILL TAKE SOME TIME**. After it finishes, the files for the toolchain will be in `setup/toolchain`.
2. Open PowerShell as Administrator and run the following commands to create the registry entries for the toolchain, be sure to replace `InstallDir` with the path to the toolchain:
```powershell
$keyPath = "HKLM:\SOFTWARE\shishkabob\NuclearRT\Toolchain"
New-Item -Path $keyPath -Force | Out-Null
New-ItemProperty -Path $keyPath -Name "HasCMake" -Value 1 -PropertyType DWord -Force
New-ItemProperty -Path $keyPath -Name "HasZig" -Value 1 -PropertyType DWord -Force
New-ItemProperty -Path $keyPath -Name "HasNinja" -Value 1 -PropertyType DWord -Force
New-ItemProperty -Path $keyPath -Name "HasEmsdk" -Value 1 -PropertyType DWord -Force
New-ItemProperty -Path $keyPath -Name "InstallDir" -Value "C:\PATH\TO\YOUR\setup\toolchain" -Force
```

NuclearRT will now use its bundled toolchain which should result in much faster builds.
</details>

## Contributing

Contributions are welcome! Please open an issue or pull request to contribute.

## License

- The [exporter](exporter/) and other NuclearRT code not covered by the runtime license are licensed under the [GNU Affero General Public License, version 3](LICENSE), unless otherwise noted.
- The [runtime](runtime/) and the NuclearRT-generated portions of generated source code are licensed under the [zlib License](runtime/LICENSE).
- Third-party libraries and other third-party code retain their own licenses. See their source headers and/or accompanying license notices.

## Credits

- [Clickteam](https://www.clickteam.com/) for making Fusion.
- [MP2](https://www.mp2.dk/) for making Chowdren and inspiring me to make this runtime and making the Fusion plugin.
- [CTFAK](https://github.com/CTFAK) for making the decompiler used in this project.
