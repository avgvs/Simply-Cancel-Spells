# Simply Cancel Spells

An SKSE plugin for Skyrim Special Edition and Anniversary Edition, 1.5.97 through 1.7.x.

Press **Ready/Sheathe** (R by default) while a spell is being charged, held ready, or concentrated, and the spell is **cancelled**, with your hands still raised. Nothing is sheathed. When no spell is in the making, Ready/Sheathe works as always.

In the base game, the only way to cancel a charged spell such as Fireball without casting it is to sheathe.

## Requirements

- [SKSE](https://skse.silverlock.org/)
- [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)

## Settings

`Data\SKSE\Plugins\SimplyCancelSpells.ini` is read when the game starts:

| Setting | Default | What it does |
|---|---|---|
| `bCancelCharging` | 1 | Cancel a spell being charged, or charged and held ready (Fireball, Ice Spike...) |
| `bCancelConcentration` | 1 | Cancel a spell being concentrated (Flames, Healing...) |
| `bRefundMagicka` | 0 | Give back the magicka of a cancelled spell |

The log is written to `Documents\My Games\Skyrim Special Edition\SKSE\SimplyCancelSpells.log`.

## How it works

The plugin hooks the game's handler of the Ready/Sheathe control (`ReadyWeaponHandler::ProcessButton`). When the key is pressed while either hand holds a spell in the making, the plugin interrupts the cast and swallows that key press, so the sheathe never happens.

## Building

Requirements:
- Visual Studio 2022 with the C++ tools and a Windows SDK
- CMake
- vcpkg

```
git clone --recurse-submodules <this repository>
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release
```

CMake applies `patches/commonlibsse-ng-skyrim-1.7.patch` to the CommonLibSSE-NG submodule on configure. CharmedBaryon's CommonLibSSE-NG (MIT) predates Skyrim 1.7.99; the patch adds the new address library format and the SKSE flag that SKSE 2.3+ requires to load a plugin on 1.7.

The plugin is `build\Release\SimplyCancelSpells.dll`. It installs to `Data\SKSE\Plugins\`, together with `SimplyCancelSpells.ini`.

## Credits

- A.V.G.V.S: idea, testing, and author
- Claude (Anthropic): code, written with A.V.G.V.S
- [CommonLibSSE NG](https://github.com/CharmedBaryon/CommonLibSSE-NG) (MIT), with [spdlog](https://github.com/gabime/spdlog) (MIT)

## License

MIT, see [LICENSE](LICENSE).
