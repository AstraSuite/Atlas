# AUR packaging

The three Arch User Repository packages for Atlas, one folder each, laid out the
way their AUR git repositories are (a `PKGBUILD` and its `.SRCINFO`).

| Package | Builds from | Notes |
| --- | --- | --- |
| `astra-atlas` | the release tarball (`astra-atlas-<version>.tar.gz`) | CMake build against Qt 6 and KF6 |
| `astra-atlas-git` | `main` on GitHub | version from `git describe` |
| `astra-atlas-bin` | the release binary (`astra-atlas-v<version>`) | x86_64 only; desktop entry, icon and licence from the tag |

All three install the same files (`/usr/bin/atlas`, the desktop entry and the
icon), so they conflict with each other; `-git` and `-bin` provide `astra-atlas`.

## Releasing

Pushing a tag (`git tag v2.1.0 && git push origin v2.1.0`) runs the Release
workflow, which builds and uploads the tarball and binary, then updates all
three AUR packages:

1. `update.sh <version>` points `astra-atlas` and `astra-atlas-bin` at the
   release, refreshes their checksums, sets the `-git` version to the tag's
   and regenerates every `.SRCINFO`.
2. `publish-aur.sh <version>` copies each folder's `PKGBUILD` and `.SRCINFO`
   into its AUR repository and pushes. A package that isn't on the AUR yet
   (`astra-atlas-bin` at first) is created by that first push.

To retry or redo one release, run the AUR workflow by hand from the Actions
tab (Run workflow) with its tag, e.g. `v3.0.0`.

The workflow needs an `AUR_SSH_PRIVATE_KEY` repository secret: the private half
of an SSH key added to an AUR account that maintains or co-maintains all three
packages. The optional `AUR_USERNAME` and `AUR_EMAIL` repository variables name
the author of the AUR commits.

The copies here are not bumped in this repository; `update.sh` rewrites their
versions on each release. To do it by hand, run both scripts from a checkout
with the tag and your own AUR key.

To try a package locally: `cd packaging/astra-atlas-git && makepkg -si`.
