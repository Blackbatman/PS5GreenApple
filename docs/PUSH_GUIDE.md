# How to push v2.0.0 to GitHub (you push, agents never touch secrets)

Per `AGENTS.md`: publishing is an approval-gated human action, and secrets
never travel through chat. Everything below runs on **your** machine with
**your** credentials.

## 0. Situation on the remote (read this first)

While the v2.0.0 work was being finished offline, a **parallel session
published a v1.1.0 line to GitHub** (commits `1c03b63` + `2eded88`, tag
`v1.1.0`, its own release with CI assets). That line is a *different
implementation of the same brief* — the two histories diverged at `625d4b3`
(v1.0.1) and **cannot be merged file-by-file** without producing a hybrid
tree nobody has ever built or tested.

The v2.0.0 line is the superseding release. Reconciliation decision:

- `main` becomes the v2.0.0 history (requires `--force-with-lease`, step 1).
- Nothing from v1.1.0 is destroyed: the `v1.1.0` **tag and its release stay
  on GitHub** as the archived snapshot of that implementation.
- Two things the v1.1.0 line taught us are already **absorbed into v2.0.0**:
  the release publish job now waits for *every* port artifact (the v1.1.0
  publish initially dropped Windows/arm64 assets because
  `download-artifact@v4` snapshots only what exists when it starts), and the
  Windows job uses the proven msys2 pattern.

## 1. Push from the bundle

```bash
git clone https://github.com/Blackbatman/PS5GreenApple.git ps5ga-push
cd ps5ga-push

# bring in the v2.0.0 line from the bundle (main + tag, force the tag ref)
git fetch /path/to/PS5GreenApple-v2.0.0.bundle \
    'refs/heads/main:refs/heads/agent-v2' \
    '+refs/tags/v2.0.0:refs/tags/v2.0.0'
git checkout agent-v2
git log --oneline -6          # sanity: expect the 4 v2.0.0 commits + release workflow fix on top of 625d4b3
git rev-parse v2.0.0^{commit} # sanity: must equal agent-v2 tip (tag = branch)

# replace remote main with the v2.0.0 history
git push --force-with-lease origin agent-v2:main

# push the tag -> release.yml builds every port and publishes the release
git push origin v2.0.0
```

`--force-with-lease` refuses the push if someone moved `main` upstream while
you were working — if it rejects, re-run `git fetch origin` and inspect
before deciding.

If instead you have the agent session's working tree locally, replace the
bundle fetch with `git fetch origin && git push --force-with-lease origin
main && git push origin v2.0.0` executed from that tree.

## 2. Verify the release automation

1. **Actions tab**: the tag run of `release.yml` must be green on all four
   build jobs (linux-host + screenshots, macos-sim, ps5-elf, windows-host) —
   the publish job starts only after all four finish.
2. **Releases**: `v2.0.0` should appear with the body from
   `docs/RELEASE_NOTES_v2.0.0.md` and these CI assets:
   - `ps5greenapple.elf` (PS5 payload)
   - `ps5greenapple-dump-linux-x64`
   - `ps5greenapple-sim-macos-arm64`
   - `ps5greenapple-dump-win-x64.exe`
   - `ps5greenapple-screenshots-v2.0.0.zip` (21 shots)
   - `SHA256SUMS.txt` (checksums for all of the above)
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
