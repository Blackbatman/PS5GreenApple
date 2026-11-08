# How to push v2.0.1 to GitHub (you push, agents never touch secrets)

Per `AGENTS.md`: publishing is an approval-gated human action, and secrets
never travel through chat. Everything below runs on **your** machine with
**your** credentials.

## 0. Situation on the remote (resolved by this release)

The v1.1.0 line published by the parallel session is now **merged** — the
v2.0.1 merge commit has both v2.0.0 and v1.1.0 histories as parents, so
pushing `main` is a plain fast-forward. No force push, nothing rewritten.
The `v1.1.0` tag and its release stay archived on GitHub as usual.

## 1. Push from the bundle

```bash
git clone https://github.com/Blackbatman/PS5GreenApple.git ps5ga-push
cd ps5ga-push

# bring in the v2.0.1 line from the bundle (main + tag, force the tag ref)
git fetch /path/to/PS5GreenApple-v2.0.1.bundle \
    'refs/heads/main:refs/heads/agent-v2' \
    '+refs/tags/v2.0.1:refs/tags/v2.0.1'
git checkout agent-v2
git log --oneline -8          # sanity: merge commit "v2.0.1 merge ..." on top,
git log --oneline -1 v2.0.1   # tag = same tip

# fast-forward push (origin/main is a parent of the merge commit)
git push origin agent-v2:main

# push the tag -> release.yml builds every port and publishes the release
git push origin v2.0.1
```

## 2. Verify the release automation

1. **Actions tab**: the tag run of `release.yml` must be green on all ten
   build jobs — the publish job starts only after every one of them:
   linux-host (+ 25 screenshots), linux-arm64, macos-sim (arm64),
   macos-sim-intel, macos-universal, windows-dump-x64, windows-dump-x86,
   windows-sim-x64, windows-sim-x86, ps5-elf.
2. **Releases**: `v2.0.1` should appear with the body from
   `docs/RELEASE_NOTES_v2.0.1.md` and the per-port assets listed in §Release
   assets there (ELF, dumps, sims, screenshots zip, SHA256SUMS.txt).
3. Anonymous check: open the release URL in a private window.

## 3. Attach the homebrew package (optional but recommended)

On the release page → *Edit* → drag
`PS5GreenApple-Homebrew-Package-v2.0.1.zip` (sha256 printed below) → save.

```
sha256sum PS5GreenApple-Homebrew-Package-v2.0.1.zip
```

## 4. Token hygiene (so we never do this again)

- The PAT used in earlier sessions should already be **revoked**
  (Settings → Developer settings → Personal access tokens).
- If you ever need a new one: fine-grained, **Contents: read/write only**,
  scoped to this one repo, short expiry — and paste it only into `git`
  credential storage (`git config credential.helper store` on push, or use
  the GitHub CLI `gh auth login`), **not into chat**.
- Agents will keep asking you to push rather than asking for the token —
  that is the AGENTS.md rule working as intended.

## 5. After the release

- `sha256sum -c SHA256SUMS.txt` inside the extracted package, then
  `./send-linux-macos.sh <PS5-IP>` (or the `.ps1` on Windows).
- Real-console smoke: boot logo → desktop → NEXUS → L1 to the Boot Manager
  → pick a Linux entry → detail card shows the honest PS5 status → L1 back
  → INITIATE Omarchy → splash wordmark reads `omarchy`.
- Desktop QEMU smoke (host sims): drop an ISO into
  `$HOME/PS5GreenApple/ISOs/`, open NEXUS → Boot Manager → select the
  matching entry → LAUNCH VM.
- First-ever Windows run: `build\x64\ps5greenapple-dump.exe --script
  scripts/demo-script.txt --outdir shots` and eyeball a few PNGs — that
  closes the last open evidence item in `feature_list.json`.
