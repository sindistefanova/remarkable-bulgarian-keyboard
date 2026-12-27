# Bulgarian keyboard on reMarkable Paper Pro

Two small add-ons that let you type Bulgarian on a reMarkable Paper Pro running **OS 3.28**:

| File | What it does | Where it goes on the tablet |
|---|---|---|
| `bulgarian-keyboard-phonetic.rcc` | Bulgarian on-screen keyboard (traditional phonetic, ЯВЕРТЪ) | `/home/root/xovi/exthome/qt-resource-rebuilder/` |
| `bg-keys.so` (version 0.1.4) | Bulgarian typing on a Bluetooth keyboard | `/home/root/xovi/extensions.d/` |

<p>
  <img src="images/bluetooth-keyboard.jpg" alt="Typing Bulgarian on a reMarkable Paper Pro with a Bluetooth keyboard" width="45%">
  <img src="images/onscreen-keyboard.jpg" alt="The Bulgarian on-screen keyboard on a reMarkable Paper Pro" width="45%">
</p>

*Left: typing with a Bluetooth keyboard. Right: the Bulgarian on-screen keyboard.*

Tested on: reMarkable Paper Pro, OS 3.28.0.172, with a Bluetooth keyboard. Not tested with the Type Folio or other OS versions. Reports are welcome in [Issues](../../issues).

**Download:** both files are in the [`downloads`](downloads) folder. Open a file there and click the download button (↓ "Download raw file").

**On OS 3.29 or newer?** Don't use these. Use rmpp-lang with its Bulgarian package instead (see "Newer OS versions" at the end).

> **Use at your own risk.** Modifying your tablet can cause problems, and you are responsible for your device. This is an unofficial community project, not affiliated with or supported by reMarkable AS, and it comes with no warranty (see [LICENSE](LICENSE)).

---

## Part 1: One-time preparation

Skip any step you have already done.

### 1. Check your OS version

On the tablet: **Settings → General → Help → About**. These add-ons are for **3.28**.

### 2. Turn on developer mode

Developer mode is needed to install anything on the Paper Pro.

**Warning:** turning it on **factory resets the tablet and erases everything on it**. Sync your notebooks to your reMarkable cloud account first (or back them up), and sign in again afterwards to get them back. reMarkable's warranty doesn't cover problems caused by changes made in developer mode, and a warning appears every time the tablet starts.

1. On the tablet: **Settings → General → Paper Tablet → Software → Advanced → Developer Mode**.
2. Confirm. The tablet resets and restarts.
3. Set it up again and sign in to your reMarkable account so your files sync back.

### 3. Find the SSH password

On the tablet: **Settings → General → Help → About → Copyrights and Licenses**. Under "General Information" you'll see the username (`root`) and a password. Write the password down. It may change after a reset or update.

### 4. Connect to the tablet from your computer

1. Connect the tablet to your computer with the USB cable. Over USB the tablet's address is always `10.11.99.1`.
2. Open **Terminal** (Mac) or **PowerShell** (Windows).
3. Test the connection:

   ```
   ssh root@10.11.99.1
   ```

4. The first time, it asks "Are you sure you want to continue connecting?" Type `yes` and press Enter.
5. Enter the password. Nothing appears while you type it; that is normal. Press Enter.
6. If you see a prompt ending in `#`, you're connected. Type `exit` to leave.

If you get a big warning saying `REMOTE HOST IDENTIFICATION HAS CHANGED!` instead, see that entry under Troubleshooting. It's common with reMarkable tablets and easy to fix.

### 5. Install Vellum (the package manager)

Vellum installs xovi and its extensions. The tablet needs to be on Wi-Fi for this step.

**Easiest:** install the desktop app **reManager** on your computer, connect it to the tablet (address `10.11.99.1`, user `root`, the password from step 3), and let it install Vellum for you.

**Or by command:** follow the install instructions on the Vellum page: https://github.com/vellum-dev/vellum-cli#installation. Run the commands there while connected with `ssh root@10.11.99.1`.

### 6. Install xovi and qt-resource-rebuilder

In reManager, install the packages **xovi** and **qt-resource-rebuilder**. Or connect with `ssh root@10.11.99.1` and run:

```
vellum update
vellum add xovi qt-resource-rebuilder
```

Then start xovi:

```
/home/root/xovi/start
```

The screen goes blank for a few seconds while the interface reloads.

---

## Part 2: Install the Bulgarian keyboard

Run these in Terminal **on your computer** (not inside an SSH session). The examples assume the files are in your Downloads folder. Each command asks for the tablet's password.

1. Copy the on-screen keyboard:

   ```
   scp ~/Downloads/bulgarian-keyboard-phonetic.rcc root@10.11.99.1:/home/root/xovi/exthome/qt-resource-rebuilder/
   ```

2. Copy the Bluetooth keyboard extension:

   ```
   scp ~/Downloads/bg-keys.so root@10.11.99.1:/home/root/xovi/extensions.d/
   ```

3. Restart xovi:

   ```
   ssh root@10.11.99.1 /home/root/xovi/start
   ```

A line ending in `100%` after each `scp` means the copy worked.

**Windows:** replace `~/Downloads/` with the full path, for example `C:\Users\YourName\Downloads\`.

If you only want the on-screen keyboard, skip step 2. If you only want the Bluetooth keyboard, skip step 1.

---

## Part 3: Using it

**On-screen keyboard:** open a text box, tap the **globe key** on the keyboard and choose Bulgarian. It may be listed as `bg_BG`.

**Bluetooth keyboard:**
- **Ctrl+Space** switches between English and Bulgarian. It starts in English every time xovi starts.
- Press a letter first after switching. The extension uses it to learn your keyboard's key positions.
- Shortcuts with Ctrl (Ctrl+Z, Ctrl+B…) keep working in Bulgarian mode.
- Caps Lock gives capital Cyrillic letters.

**Traditional phonetic layout (default):**

| Key | Letter | Key | Letter |
|---|---|---|---|
| Q | я | ` (left of 1) | ч |
| W | в | [ | ш |
| Y | ъ | ] | щ |
| X | ь | \ | ю |
| Shift+X | ѝ | Ctrl+Alt+I | ѝ (with Shift: Ѝ) |
| Shift+, | „ | Shift+. | “ |

Other letters follow the sound of the English key (A = а, B = б, D = д…).

### Changing the Bluetooth keyboard layout

Run one of these on your computer, then restart xovi:

New phonetic (ЧШЕРТЪ):
```
ssh root@10.11.99.1 "mkdir -p /home/root/.config/bg-keys && echo phonetic > /home/root/.config/bg-keys/layout"
```

BDS:
```
ssh root@10.11.99.1 "mkdir -p /home/root/.config/bg-keys && echo bds > /home/root/.config/bg-keys/layout"
```

Back to traditional phonetic:
```
ssh root@10.11.99.1 "rm -f /home/root/.config/bg-keys/layout"
```

This only changes the Bluetooth keyboard, not the on-screen one.

---

## After restarting the tablet

xovi doesn't start by itself after the tablet restarts, so the add-ons stop working until you start it again:

```
ssh root@10.11.99.1 /home/root/xovi/start
```

Or use reManager. (Vellum also has a package called **tripletap** that can start xovi from the tablet itself.)

---

## Troubleshooting

**`scp: ... No such file or directory`**
Terminal can't find the file. Use the full path (`~/Downloads/bg-keys.so`), or type `scp ` (with a space), drag the file from Finder into the Terminal window, and type the rest of the command. Also check the file name: browsers sometimes save a second download as `bg-keys (1).so`.

**`scp: ... dest open ... No such file or directory`**
The folder on the tablet doesn't exist, which means xovi or qt-resource-rebuilder isn't installed. Go back to Part 1, step 6.

**`WARNING: REMOTE HOST IDENTIFICATION HAS CHANGED!`**

Your computer remembers each device's SSH "fingerprint". The tablet gets a new one after a factory reset, after developer mode is turned off and on again, or after a software update. It can happen more than once, so you may see this warning again later. Connected with a USB cable, nobody can be in between, so it's safe to clear it:

1. Remove the old fingerprint:

   ```
   ssh-keygen -R 10.11.99.1
   ```

   It should say `known_hosts updated`.

2. Run your `scp` or `ssh` command again.
3. When it asks "Are you sure you want to continue connecting?", type `yes`. The fingerprint it shows should be the same one shown in the warning.
4. Enter the tablet's password.

Because the fingerprint changed, something happened to the tablet. Before installing anything, check:

- **The password.** After a reset or developer mode change, the SSH password is usually new. Look it up again in **Settings → General → Help → About → Copyrights and Licenses**.
- **The OS version.** In **Settings → General → Help → About**. If the tablet updated to **3.29 or newer**, don't install `bg-keys.so`. Use rmpp-lang instead (see "Newer OS versions").
- **xovi.** A reset removes xovi and all mods. If `scp` says "No such file or directory" for the tablet's folder, go back to Part 1, steps 5 and 6, then install the keyboard again with Part 2.
- **After an update without a reset:** xovi is usually still there but switched off. Run `vellum reenable` over SSH, or use reManager, then restart xovi.

**Bulgarian doesn't appear in the on-screen keyboard list**
Make sure xovi was restarted after copying the file, and that qt-resource-rebuilder is installed.

**The tablet screen is stuck or blank after installing**
SSH still works. Remove the extension and restart xovi:

```
ssh root@10.11.99.1 "rm /home/root/xovi/extensions.d/bg-keys.so && /home/root/xovi/start"
```

**The Bluetooth keyboard types wrong letters**
Turn on logging and restart xovi:

```
ssh root@10.11.99.1 "mkdir -p /home/root/.config/bg-keys && touch /home/root/.config/bg-keys/debug && /home/root/xovi/start"
```

Press Ctrl+Space, type a letter, then press the keys that go wrong. Read the log:

```
ssh root@10.11.99.1 cat /home/root/.config/bg-keys/log.txt
```

Turn logging off again when done:

```
ssh root@10.11.99.1 "rm /home/root/.config/bg-keys/debug /home/root/.config/bg-keys/log.txt"
```

**Check which version of bg-keys is installed**

```
ssh root@10.11.99.1 md5sum /home/root/xovi/extensions.d/bg-keys.so
```

Version 0.1.4 gives `85756a4000ddc69a70d4f0de2641873e`. On a Mac you can check a downloaded copy with `md5 ~/Downloads/bg-keys.so`.

---

## Removing everything

```
ssh root@10.11.99.1 "rm -f /home/root/xovi/extensions.d/bg-keys.so /home/root/xovi/exthome/qt-resource-rebuilder/bulgarian-keyboard-phonetic.rcc && rm -rf /home/root/.config/bg-keys && /home/root/xovi/start"
```

---

## Before a reMarkable OS update

1. Remove `bg-keys.so` from `extensions.d` first. It was built and tested only on 3.28.
2. Check that your other xovi mods support the new version (in reManager or Vellum).
3. After the update, xovi usually needs re-enabling: connect with `ssh root@10.11.99.1` and run `vellum reenable`, or use reManager.

## Newer OS versions (3.29 and up)

Use **rmpp-lang** with its Bulgarian package (`rmpp-lang-bg`). It handles both the on-screen keyboard and physical keyboards (Type Folio, Bluetooth, USB), with БДС, new phonetic and traditional phonetic layouts. OS 3.29 also has a built-in Bulgarian on-screen layout.

Installer and instructions: https://github.com/lorancecall/rmpp-packages (in rmpp setup, tick Languages, then Bulgarian). Remove the two files above before installing it.

---

## Building from source

Everything needed to rebuild both files is in [`src`](src):

- `src/onscreen-keyboard/build.sh` builds `bulgarian-keyboard-phonetic.rcc` (needs only Python 3).
- `src/bg-keys/build.sh` builds `bg-keys.so` with an aarch64 cross compiler, Qt 6 headers and xovi's `xovigen.py`. See the comments in the script.

## License

GPL-3.0 (see [LICENSE](LICENSE)), because `bg-keys` adapts code and key maps from rmpp-lang. `src/onscreen-keyboard/make_rcc.py` comes from remarkable-russian-keyboard under the MIT license ([third_party](third_party)).

This project is not affiliated with reMarkable AS.

## Credits and sources

- On-screen keyboard method: https://github.com/vivimage/remarkable-russian-keyboard
- Bulgarian key maps and key-translation approach: https://github.com/lorancecall/rmpp-lang (GPL-3.0)
- Key layout data: xkeyboard-config `symbols/bg`, by Anton Zinoviev
- xovi: https://github.com/asivery/xovi
- Vellum: https://github.com/vellum-dev/vellum
- Developer mode (official): https://developer.remarkable.com/documentation/developer-mode
