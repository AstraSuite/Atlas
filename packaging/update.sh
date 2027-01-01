#!/bin/bash
# Points astra-atlas and astra-atlas-bin at a published release, refreshes
# their checksums and regenerates every package's .SRCINFO.
#
#   packaging/update.sh 1.4.0
#
# Run it after the release workflow has uploaded the tarball and binary for
# that tag; publish-aur.sh then pushes the packages. The Release workflow
# runs both on every tag.
set -euo pipefail

cd "$(dirname "$0")"
version=${1:?usage: update.sh <version, without the leading v>}

for pkg in astra-atlas astra-atlas-bin; do
	sed -i -e "s/^pkgver=.*/pkgver=${version}/" -e "s/^pkgrel=.*/pkgrel=1/" "${pkg}/PKGBUILD"
	(cd "${pkg}" && updpkgsums && makepkg --printsrcinfo > .SRCINFO)
done

# The -git package's version is the one makepkg would read at the tag.
if sha=$(git rev-parse --short=7 "v${version}^{commit}" 2>/dev/null); then
	sed -i -e "s/^pkgver=.*/pkgver=${version}.r0.g${sha}/" -e "s/^pkgrel=.*/pkgrel=1/" astra-atlas-git/PKGBUILD
fi
(cd astra-atlas-git && makepkg --printsrcinfo > .SRCINFO)

# updpkgsums leaves the downloads behind
rm -f astra-atlas/*.tar.gz astra-atlas-bin/astra-atlas-v* astra-atlas-bin/atlas-* astra-atlas-bin/LICENSE-*
