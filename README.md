# Classic Overtime 8.2.6 RC8

![Overtime](Resources/Icon128.png)

Build an Outpost, put your first workshops to work and transform the platform into the Rift. Overtime replaces the HUB and Space Elevator progression with its own production chains and research.

**[Download Overtime Updater 1.1.3](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/OvertimeUpdater.exe)** · [Windows ZIP](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/Overtime-8.2.6-Windows.zip) · [All RC8 downloads](https://github.com/darylbwickham-design/Overtime/releases/tag/v8.2.6)

**Windows x64 · Steam or Epic · Satisfactory CL 588266 · SML 3.12.1**

RC8 is the **8.2.6 prerelease** for playtesting. The updater and in-game mod list show **8.2.6**. Check for RC8 in the release notes before reinstalling. This repository holds the source and [development history](docs/classic-history.md) for the single Classic plugin, `Highwater`.

> [!IMPORTANT]
> **Use DirectX 12.** Vulkan can crash or hang when you quit. RC4 was playtested on Steam with DX12. The Epic build is included but has not been playtested.
>
> **Start a new Classic save.** Back up your saves first. Even separate game installations can share saves. Do not load a modular Overtime save.

[Use the installer](#use-the-installer) · [Install manually](#install-the-mod-manually) · [Build the mod](#build-the-mod-from-source) · [Build the installer](#build-the-installer-from-source)

## What's new in 8.2.6 RC8

- **Cryo transfer.** On a fresh game with onboarding enabled, wake in the capsule and ride the transfer lift into the starting pod. Disable any standalone CryoPod prototype before testing. RC8 keeps the RC7 briefing and the existing final exit. Save compatibility across versions and in-game playback are pending testing.
- **Pod 03.** Start a new save with onboarding enabled to see the revised arm sequence on the drop-pod monitor. The briefing has new ADA speech, display effects and English captions. Master affects both tracks. Dialogue controls ADA and Sound Effects controls the display. Skipping onboarding skips the briefing.
- **Voice playback.** RC6 adds 6 dB at playback to both ADA and artefact voices. Master and Dialogue still control them. Mercer Sphere and Somersloop proximity voices are audio only. Regular ADA subtitles are unchanged.
- **Landing.** Overtime's “Landing confirmed” replaces the vanilla congratulations at pod exit. Vanilla ADA and alien dialogue are filtered during gameplay.
- **Machines.** The update realigns 78 machine bodies and their connections. The Rolling Mill inputs are four metres apart, and the Powered Miner rotates around its resource node.
- **Workshops and drills.** Construction reserves a free drive before placement. Dismantling releases it immediately. Compact drills filter output for the selected ore, including chalk, and retain their recipe on reload.
- **Outpost.** Placement accounts for raised terrain. Both Build Gun views show the deployed Outpost with the folded Rift.

See the [changelog](CHANGELOG-826.md) and [test results and remaining gaps](CLASSIC-TEST-LEDGER.md).

## Use the installer

Download [Overtime Updater 1.1.3](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/OvertimeUpdater.exe) if you don't already have it. **Refresh** checks for mod releases only.

1. Install SML 3.12.1 for your store. Close Satisfactory and Satisfactory Mod Manager (SMM).
2. Run the updater, click **Browse…** and select the game folder containing `Engine` and `FactoryGame`. Click **Check** and confirm the store, path and game version.
3. To keep a separate installation, click **Create second profile** and choose a parent folder outside the original game and its launcher library. The updater creates and selects **Satisfactory - Overtime** there. Allow space for the entire game and its current mods. After copying, choose **Yes** for an optional desktop shortcut to the second profile. Saves are shared. Skip this step to use the original installation.
4. Click **Refresh** and select **8.2.6 | Prerelease**. Click **Install selected** or **Update / reinstall** and confirm the destination. The updater verifies the package signature.
5. Keep SMM closed, open your store client, choose the installation under **Game profile** and click **Launch game**. [Check which installation launched](#check-your-installation) before starting a new world.

### Check your installation

Check **Mods → Overtime** for **8.2.6**. If you launched a second copy, right-click the running game in Task Manager and choose **Open file location**. Steam can redirect a launch to its registered installation. If the path points to the wrong folder, exit before opening a save.

Play through the landing and salvage the pod, or skip onboarding to receive the Outpost Kit and workshop training. Open the Build Gun to place your Outpost.

### Manage your installation

Close the game and SMM before changing files. Choose an installation under **Game profile** and check the path below it. Use **Rename** to give a profile a name such as Main Game or Overtime. Renaming keeps the folder and shortcut unchanged. To add an existing copy, use **Browse…** and click **Check**. The updater remembers checked folders and your last selection.

- **Update** — Click **Refresh**, choose a version and click **Update / reinstall**. Enable the mod first if disabled.
- **Disable Overtime** moves the mod to `OvertimeBackups\Disabled` in the selected game folder. **Enable Overtime** moves it back without downloading it again.
- **Install offline** — Keep the [Windows ZIP](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/Overtime-8.2.6-Windows.zip) and its [matching signature](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/Overtime-8.2.6-Windows.zip.sig) together with their original filenames. Click **Signed ZIP…** and select the ZIP. The updater caches signed downloads in `OvertimeBackups\Packages`.
- **Restore previous build** switches back to the last plugin backup. Back up your saves separately.

## Install the mod manually

Install SML 3.12.1 first. Close Satisfactory and Satisfactory Mod Manager (SMM). Download [Overtime-8.2.6-Windows.zip](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/Overtime-8.2.6-Windows.zip) and [SHA256SUMS.txt](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/SHA256SUMS.txt). Run this command in PowerShell from the download folder.

```powershell
Get-FileHash .\Overtime-8.2.6-Windows.zip -Algorithm SHA256
```

Compare the hash with the standard Windows ZIP entry in `SHA256SUMS.txt`. Stop if they differ. Files labelled RC4, RC5 or RC6 are earlier builds for rollback.

### Option 1 — Install in your existing game

Find the Satisfactory folder containing `Engine` and `FactoryGame`. [Install the files](#install-the-files) there, launch through Steam or Epic and [check your installation](#check-your-installation). SMM may replace manual changes when it syncs that installation.

### Option 2 — Create a separate Overtime installation

1. Check that you have room for a second copy of the entire game. In File Explorer, **copy** the whole Satisfactory folder to a location outside the launcher library, such as `D:\Games\Satisfactory - Overtime`. This copies SML and your current mods too.
2. Open the copy. Confirm that `FactoryGame\Mods\SML\SML.uplugin` is present. Keep SMM pointed at the original folder.
3. [Install the files](#install-the-files) in the **copy** unless it already contains the signed RC8 package. Then [create a desktop shortcut](#create-a-desktop-shortcut).

Both installations can see the same saves. Use a distinct save name for Overtime. Store updates to the original game may leave the copy on an older build.

### Install the files

1. Extract the ZIP into a temporary folder. In your chosen installation, move any existing `FactoryGame\Mods\Highwater` folder outside `Mods` as a backup.
2. Create `FactoryGame\Mods\Highwater` and copy the **contents of the extracted Windows folder** into it. Check the layout below.
3. To undo the install, close the game and SMM, move the new Highwater folder out and put your backup back in its place.

```text
Satisfactory/
  FactoryGame/Mods/
    SML/
    Highwater/
      Highwater.uplugin
      Binaries/Win64/
      Content/Paks/Windows/
      Resources/
```

### Create a desktop shortcut

1. Open the copied folder. Find the game application beside `Engine` and `FactoryGame`. On Steam this is `FactoryGameSteam.exe`. On Epic look for the FactoryGame application for your store.
2. Right-click the application and choose **Show more options → Send to → Desktop (create shortcut)**. Rename the shortcut **Satisfactory – Overtime**.
3. Right-click the desktop shortcut and open **Properties → Shortcut**. Check that **Target** points to the copy and **Start in** is the copied folder. A Steam target might be `"D:\Games\Satisfactory - Overtime\FactoryGameSteam.exe"`.
4. Open your store client, use the new shortcut and [check which installation launched](#check-your-installation).

## Build the mod from source

Use Windows x64, Visual Studio 2022 with Desktop development with C++, MSVC v143 and Windows SDK, Python 3.12, the Satisfactory **5.6.1-CSS** Unreal fork and a prepared SML 3.12.1 development project for CL 588266. Obtain the engine and game SDK separately from the [Satisfactory modding setup guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/index.html). The SDK project must include its normal SML and Wwise dependencies.

1. Clone the [development branch](https://github.com/darylbwickham-design/OvertimeClassic/tree/development-8.2.6) from a short path in PowerShell. Compare the commit with the source link in the release notes. For ongoing development, follow the [checkpoint guide](CONTRIBUTING.md).

   ```powershell
   git clone --single-branch --branch development-8.2.6 https://github.com/darylbwickham-design/OvertimeClassic.git
   Set-Location OvertimeClassic
   git rev-parse HEAD
   ```

2. Use a disposable copy of your SDK containing `FactoryGame.uproject` with no existing `Mods\Highwater`. Set the engine path to the directory containing `Build\BatchFiles\Build.bat`. Choose new paths for the art project and output on each build.

   ```powershell
   py -3.12 .\BuildTools\build.py --engine "D:\UECSS\Engine" --sdk "D:\OT\SDK" --art "D:\OT\Art" --out "D:\OT\Output"
   ```

3. The script reconstructs and verifies the Rift rig, builds the Steam and Epic Shipping DLLs, cooks the Unreal source assets in a separate content project, then creates the IoStore containers and ZIP. The [build script](BuildTools/build.py) is the current build entry point. The older generators in Tools are optional.
4. Find `Overtime-8.2.6-Windows.zip` in the output folder and follow the manual layout above. Your build is unsigned. The official updater accepts packages signed with the release key.

## Build the installer from source

Use the **.NET 10 SDK** on Windows x64. Run these commands from the repository root. No Unreal installation is required for the installer.

```powershell
dotnet publish .\Installer\Updater -c Release -o .\dist -p:DebugType=None
dotnet run --project .\Installer\Checks
dotnet run --project .\Installer\Checks -- network
```

Open `dist\OvertimeUpdater.exe`. The first test checks release filtering and rejects a tampered package. The network test queries GitHub. To exercise installation and rollback in a temporary folder, close SMM and the game, place the official ZIP and signature together and run the following with your own paths.

```powershell
dotnet run --project .\Installer\Checks -- "D:\SteamLibrary\steamapps\common\Satisfactory" "D:\Downloads\Overtime-8.2.6-Windows.zip" 8.2.6
```

[Installer source](Installer/Updater) · [Download updater source](https://github.com/darylbwickham-design/Overtime/releases/download/v8.2.6/OvertimeUpdater-source.zip) · [Public verification key](Installer/Updater/Release.pub) · [Installer licence](Installer/LICENSE)
