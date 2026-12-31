<p align="center"><img src="assets/pippo.svg" alt="pippo logo" width="96"></p>

# pippo

Voice typing for Windows. Hold a key, speak, let go, and the text is pasted where you're typing.

- Speech is recognised on your computer
- Picks the language automatically
- Writes Hindi, Bengali and other languages in English letters
- Learns vocabulary from your corrections

## Use

| Keys | Action |
|---|---|
| Hold Left Alt | Dictate |
| Double-tap Left Alt | Hands-free; tap to finish |
| Esc | Cancel hands-free |
| Ctrl+Alt+V | Paste last dictation |

## Privacy

Audio and text stay on your computer. pippo goes online to download models and updates, and to check GitHub for a new version.

**Learn from my corrections is on by default.** For up to 30 seconds after a dictation, it follows your typing in that window, then reads the corrected text back from the box where Windows allows it. A clear fix (such as github to GitHub) is learned at once, others the second time, and a notification lets you undo it. You can turn it off on the Vocabulary page.

## Build

You need Blood 0.0.26, clang, MSVC build tools with the Windows SDK, git and Rust (MSVC).

```powershell
pwsh scripts\setup.ps1
blood build pippo.main -o pippo.exe
```

## Credits

[MIT License](LICENSE). Built with [Blood](https://blood-lang.org) and [tinyasr](https://github.com/dkaraush/tinyasr). See [third-party notices](THIRD_PARTY_NOTICES.md).
