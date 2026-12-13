# Release preparation and publishing

## Local checks (no GitHub changes)

From the source root, run `./build_all.sh`, repeat with the sanitizer configuration in [BUILDING.md](BUILDING.md), and verify the ABI export set. Package with:

```bash
sudo apt install zip unzip binutils
./packaging/package_release.sh
```

The script produces a Linux ZIP in `dist/` using a runtime-only Release build. It checks the origin-relative library path, executable launch with its packaged core, and archive integrity. The archive uses `bin/CipherLynx` and `lib/libCipherLynxCore.so.1`, with an installed `$ORIGIN/../lib` runpath. For Ubuntu compatibility, build on Ubuntu 24.04; a package built on a newer distribution may need newer glibc/libstdc++.

Keep private ROMs, BIOS files, saves, gameplay captures, build caches, private handoff documentation and credentials outside the repository and release ZIPs. Only the public source and approved release files should be committed. Original core/branding redistribution terms remain a maintainer decision; reused MIT notices are preserved.

## GitHub release (only with explicit maintainer authorization)

1. Review the local release candidate and remaining native-device checklist.
2. Commit/push the approved source tree to `main` and confirm the Ubuntu CI workflow succeeds.
3. In Actions, select **Publish CipherLynx v0.3.1**, choose `main`, type `v0.3.1` in the confirmation input and dispatch. Ordinary pushes do not publish releases. Alternatively, an explicitly authorized main-branch commit with the exact message `Authorize CipherLynx v0.3.1 pre-release [publish-v0.3.1]` triggers the same guarded workflow when manual dispatch is unavailable.
4. The workflow builds/tests on Ubuntu 24.04 and generates Linux/source ZIPs and SHA-256 checksums. Only the publish job has write permission. It refuses an existing `v0.3.1` tag and publishes a pre-release, not a replacement or forced tag update.
5. Review the assets and release notes on GitHub. Download the package and verify its checksum. Promotion to a stable release is a separate maintainer decision.

The workflow has not yet been executed on GitHub. Local package checks are not evidence of a successful remote run.
