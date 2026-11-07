# How to push v2.0.0 to GitHub (you push, agents never touch secrets)

Per `AGENTS.md`: publishing is an approval-gated human action, and secrets
never travel through chat. Everything below runs on **your** machine with
**your** credentials.

## 0. What you received

- `PS5GreenApple-v2.0.0.bundle` — a git bundle containing `main` and the
  tag `v2.0.0` (everything verified: 0-warning builds on host, Windows
  x64/x86, deterministic PS5 ELF `d5361a11…`, 21 rendered shots).
- `PS5GreenApple-Homebrew-Package-v2.0.0.zip` — the distributable package
  (also rebuilt by CI-style script; `SHA256SUMS.txt` inside).

## 1. Push from the bundle

```bash
git clone https://github.com/Blackbatman/PS5GreenApple.git ps5ga-push
cd ps5ga-push
git fetch /path/to/PS5GreenApple-v2.0.0.bundle main:agent-v2 && git checkout agent-v2
git log --oneline -5          # sanity: expect 074666b.. on top of 625d4b3
git checkout main
git merge --ff-only agent-v2  # fast-forward, no force-push
git push origin main          # triggers CI (ci.yml) on push
git push origin v2.0.0        # triggers release.yml -> publishes the GitHub Release
```

If you have the working tree from the agent session instead, skip the
bundle: `git push origin main && git push origin v2.0.0`.

## 2. Verify the release automation

1. **Actions tab**: the push run of `ci.yml` must be green — host shots,
   macOS sim, PS5 ELF. The v2.0.0 tag run also runs `release.yml`
   (publish job) and appends CI-built artifacts to the release.
2. **Releases**: `v2.0.0` should appear with the CI assets plus anything
   you attach manually (e.g. the homebrew package zip below).
3. Anonymous check: open the release URL in a private window.

## 3. Attach the homebrew package (optional but recommended)

On the release page → *Edit* → drag
`PS5GreenApple-Homebrew-Package-v2.0.0.zip` (sha256 printed below) → save.

```
sha256sum PS5GreenApple-Homebrew-Package-v2.0.0.zip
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
- Real-console smoke: boot logo → desktop → NEXUS → pick Omarchy → INITIATE
  → splash wordmark should read `omarchy`.
- First-ever Windows run: `build\x64\ps5greenapple-dump.exe --script
  scripts/demo-script.txt --outdir shots` and eyeball a few PNGs — that
  closes the last open evidence item in `feature_list.json`.
